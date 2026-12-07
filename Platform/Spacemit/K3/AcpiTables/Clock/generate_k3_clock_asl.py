#!/usr/bin/env python3
"""Generate K3 clock PowerResources and device _PR0 lists (stdlib only)."""

import argparse
import ast
import re
from dataclasses import dataclass
from pathlib import Path


def fail(message):
    raise SystemExit(f"error: {message}")


def parse_scalar(value, path, line_number):
    value = value.strip()
    if value == "null":
        return None
    if value in {"true", "false"}:
        return value == "true"
    if value.startswith("[") and value.endswith("]"):
        content = value[1:-1].strip()
        return [
            parse_scalar(item, path, line_number)
            for item in content.split(",")
        ] if content else []
    if value.startswith(("'", '"')):
        try:
            return ast.literal_eval(value)
        except (SyntaxError, ValueError) as error:
            fail(f"{path}:{line_number}: invalid quoted scalar: {error}")
    try:
        return int(value, 0)
    except ValueError:
        return value


def parse_yaml_subset(text, path):
    """Read the block mappings/lists and scalar forms used by the data files."""
    lines = []
    for line_number, raw in enumerate(text.splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#"):
            continue
        prefix = raw[:len(raw) - len(raw.lstrip())]
        if "\t" in prefix:
            fail(f"{path}:{line_number}: indentation must use spaces")
        lines.append((len(prefix), raw.strip(), line_number))

    def split_mapping(content, line_number):
        if ":" not in content:
            fail(f"{path}:{line_number}: expected key: value")
        key, value = content.split(":", 1)
        if not key.strip():
            fail(f"{path}:{line_number}: empty mapping key")
        return key.strip(), value.strip()

    def parse_node(index, indent):
        if lines[index][0] != indent:
            fail(f"{path}: invalid indentation")
        if lines[index][1].startswith("- "):
            return parse_sequence(index, indent)
        return parse_mapping(index, indent)

    def parse_mapping(index, indent):
        result = {}
        while index < len(lines):
            current, content, number = lines[index]
            if current != indent or content.startswith("- "):
                break
            key, value = split_mapping(content, number)
            if key in result:
                fail(f"{path}:{number}: duplicate key {key}")
            index += 1
            if value:
                result[key] = parse_scalar(value, path, number)
            elif index < len(lines) and lines[index][0] > indent:
                result[key], index = parse_node(index, lines[index][0])
            else:
                result[key] = None
        return result, index

    def parse_sequence(index, indent):
        result = []
        while index < len(lines):
            current, content, number = lines[index]
            if current != indent or not content.startswith("- "):
                break
            item = content[2:].strip()
            index += 1
            colon = item.find(":")
            is_mapping = colon >= 0 and (
                colon == len(item) - 1 or item[colon + 1].isspace()
            )
            if not is_mapping:
                result.append(parse_scalar(item, path, number))
                continue
            key, value = split_mapping(item, number)
            mapping = {}
            if value:
                mapping[key] = parse_scalar(value, path, number)
            elif index < len(lines) and lines[index][0] > indent + 2:
                mapping[key], index = parse_node(index, lines[index][0])
            else:
                mapping[key] = None
            if index < len(lines) and lines[index][0] > indent:
                continuation, index = parse_mapping(index, indent + 2)
                for child, value in continuation.items():
                    if child in mapping:
                        fail(f"{path}:{number}: duplicate key {child}")
                    mapping[child] = value
            result.append(mapping)
        return result, index

    if not lines:
        fail(f"{path} is empty")
    result, end = parse_node(0, 0)
    if end != len(lines):
        fail(f"{path}:{lines[end][2]}: unsupported syntax or indentation")
    if not isinstance(result, dict):
        fail(f"{path} must contain a YAML mapping")
    return result


def load_yaml(path):
    try:
        return parse_yaml_subset(path.read_text(), path)
    except OSError as error:
        fail(f"cannot read {path}: {error}")


def name(prefix, index):
    digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    if not 0 <= index < 36**3:
        fail("generated object count exceeds ASL NameSeg capacity")
    suffix = ""
    for _ in range(3):
        suffix = digits[index % 36] + suffix
        index //= 36
    return prefix + suffix


def parents(clock):
    return clock.get("parents", [clock.get("parent")])


def parent_keys(clock):
    return [parent["key"] for parent in parents(clock)
            if parent and "key" in parent]


def integer(value, lower, upper, description):
    if type(value) is not int or not lower <= value <= upper:
        fail(f"{description}: expected integer in [{lower}, {upper}]")
    return value


@dataclass(frozen=True)
class ResourceList:
    gates: tuple


@dataclass(frozen=True)
class InvalidParent:
    reason: str


@dataclass(frozen=True)
class MuxBranch:
    mux: tuple
    cases: tuple


def asl_name(value, description):
    if not isinstance(value, str) or not re.fullmatch(r"[A-Z][A-Z0-9_]{3}", value):
        fail(f"{description}: asl_name must be four characters, starting with A-Z")
    return value


class Generator:
    def __init__(self, topology, consumers):
        if topology.get("version") != 1:
            fail("unsupported topology version (expected 1)")
        if consumers.get("version") != 1:
            fail("unsupported consumer version (expected 1)")
        if consumers.get("namespace", r"\_SB.CCU0") != r"\_SB.CCU0":
            fail(r"only namespace \_SB.CCU0 is supported")
        self.providers = self.unique(topology.get("providers", []), "name")
        self.clocks = self.unique(topology.get("clocks", []), "key")
        self.external = set(topology.get("external_clocks", []))
        self.profiles = self.unique(consumers.get("profiles", []), "identifier")
        self.keep_alive = consumers.get("keep_alive", [])
        if not self.profiles:
            fail("consumer file contains no profiles")
        self.registers = {}
        self.register_paths = {}
        self.validate()
        self.boundaries = set(self.keep_alive) | {
            key for key, clk in self.clocks.items()
            if clk.get("critical") or clk.get("kind") == "plla"
        }
        self.protect_preserved_paths()
        self.closure = set()
        for profile in self.profiles.values():
            for key in profile["clocks"]:
                self.add_closure(key)
        self.gates = {}
        self.clock_gate = {}
        self.mux_keys = {}
        for key in sorted(self.closure):
            if key in self.boundaries:
                continue
            clock = self.clocks[key]
            if "mux" in clock:
                self.register_address(clock, "mux")
                mux = clock["mux"]
                shift = integer(mux.get("shift"), 0, 31, f"{key}: mux shift")
                width = integer(mux.get("width"), 1, 32 - shift, f"{key}: mux width")
                if not 0 < len(clock.get("parents", [])) <= 1 << width:
                    fail(f"{key}: parent table does not fit mux width")
                mux_id = (self.register_address(clock, "mux"), shift, width)
                self.mux_keys.setdefault(mux_id, []).append(key)
            if "gate" in clock:
                address, mask, inverted = self.gate_spec(key)
                identity = (address, mask)
                if identity in self.gates:
                    if self.gates[identity]["inverted"] != inverted:
                        fail(f"{key}: conflicting polarity for shared gate")
                else:
                    self.gates[identity] = {"inverted": inverted, "keys": []}
                self.gates[identity]["keys"].append(key)
                self.clock_gate[key] = identity
        self.ufs_gate = self.clock_gate.get("apmu:CLK_APMU_UFS_ACLK")
        self.ufs_ref_register = None
        if self.ufs_gate is not None:
            # Restore the original UFS handoff sequence, not a generic reset API.
            if self.gate_spec("apmu:CLK_APMU_UFS_ACLK", False) != (0xD4282A68, 0x2, False):
                fail("UFS sequence requires the K3 ACLK gate at 0xD4282A68 bit1")
            ref_key = "pll:CLK_PLL1_D64"
            if ref_key not in self.clocks or ref_key not in self.boundaries:
                fail("UFS sequence requires protected PLL1_D64; add "
                     "apmu:CLK_APMU_UFS_REFCLK to consumer keep_alive")
            if self.gate_spec(ref_key, False) != (0xD4090104, 0x80000000, False):
                fail("UFS sequence requires the K3 reference gate at 0xD4090104 bit31")
            self.ufs_ref_register = self.register_address(self.clocks[ref_key], "gate")
        self.check_overlaps()
        # Choose canonical names from the full topology, not selected consumer order.
        self.gate_names = {}
        for key, clock in sorted(self.clocks.items()):
            for block in ("gate", "mux"):
                if block in clock:
                    address = self.register_address(clock, block, False)
                    if address in self.registers:
                        self.register_address(clock, block)
            if "gate" in clock:
                address, mask, _ = self.gate_spec(key, False)
                gate = (address, mask)
                if gate in self.gates:
                    self.gate_names.setdefault(gate, self.clock_path(key))
        self.register_names = {
            address: min(paths) for address, paths in self.register_paths.items()
        }
        self.orders = self.resource_orders()
        self.trees = {}
        self.profile_stats = {}
        for identifier, profile in sorted(self.profiles.items()):
            self.trees[identifier] = self.build_profile_tree(identifier, profile)

    @staticmethod
    def unique(items, field):
        if not isinstance(items, list):
            fail(f"{field}: expected a list")
        result = {}
        for item in items:
            if not isinstance(item, dict):
                fail(f"{field}: expected a mapping")
            key = item.get(field)
            if not isinstance(key, str) or not key or key in result:
                fail(f"duplicate or missing {field}: {key}")
            result[key] = item
        return result

    def validate(self):
        if not isinstance(self.keep_alive, list):
            fail("consumer keep_alive must be a list of clock keys")
        if any(not isinstance(key, str) for key in self.keep_alive):
            fail("consumer keep_alive clock keys must be strings")
        if len(set(self.keep_alive)) != len(self.keep_alive):
            fail("consumer keep_alive contains duplicate clock keys")
        for key in self.keep_alive:
            if key not in self.clocks:
                fail(f"consumer keep_alive: unknown clock {key}")
        provider_names = {"LIST", "CKPR", "CKMX", "_HID", "_STA"}
        for provider, item in self.providers.items():
            integer(item.get("base"), 0, 0xFFFFFFFFFFFFFFFF, f"{provider}: base")
            integer(item.get("size"), 4, 0xFFFFFFFF, f"{provider}: size")
            namespace = asl_name(item.get("asl_name"), provider)
            if namespace in provider_names:
                fail(f"{provider}: duplicate or reserved provider ASL name")
            provider_names.add(namespace)
        exported = set()
        names = set()
        clock_names = set()
        for key, clock in self.clocks.items():
            if "keep_alive" in clock:
                fail(f"{key}: keep_alive belongs in the consumer file's top-level list")
            if type(clock.get("critical", False)) is not bool:
                fail(f"{key}: critical must be boolean")
            provider = clock.get("provider")
            if provider not in self.providers:
                fail(f"{key}: unknown provider")
            resource_name = asl_name(clock.get("asl_name"), key)
            if resource_name == "REGS" or (provider, resource_name) in clock_names:
                fail(f"{key}: duplicate or reserved clock ASL name")
            clock_names.add((provider, resource_name))
            local_id = integer(clock.get("local_id"), 0, 0xFFFF, f"{key}: local_id")
            c_name = clock.get("c_name")
            if not isinstance(c_name, str) or (provider, c_name) in names:
                fail(f"{key}: duplicate or invalid C name")
            if (provider, local_id) in exported:
                fail(f"{key}: duplicate provider-local clock ID")
            exported.add((provider, local_id))
            names.add((provider, c_name))
            if clock.get("control") not in {"gateable", "transparent"}:
                fail(f"{key}: unsupported clock control")
            if ("gate" in clock) != (clock["control"] == "gateable"):
                fail(f"{key}: control/gate mismatch")
            if "parents" in clock and ("mux" not in clock or "parent" in clock):
                fail(f"{key}: parent array requires a mux and no fixed parent")
            for parent in parents(clock):
                if parent is None:
                    continue
                if not isinstance(parent, dict) or len(parent) != 1:
                    fail(f"{key}: invalid parent description")
                if "key" in parent:
                    if parent["key"] not in self.clocks:
                        fail(f"{key}: unknown parent {parent['key']}")
                elif parent.get("external") not in self.external:
                    fail(f"{key}: unknown external parent")
        self.topological({key: set(parent_keys(clk))
                          for key, clk in self.clocks.items()}, "clock graph")
        methods = set()
        for identifier, profile in self.profiles.items():
            method = asl_name(profile.get("asl_method"), identifier)
            if method in methods:
                fail(f"{identifier}: duplicate selector method name")
            methods.add(method)
            resources = profile.get("power_resources", [])
            if not isinstance(resources, list) or any(
                    not isinstance(path, str) or not re.fullmatch(
                        r"\\(?:[A-Z_][A-Z0-9_]{0,3}\.)*[A-Z_][A-Z0-9_]{0,3}", path)
                    for path in resources):
                fail(f"{identifier}: power_resources must be absolute ASL paths")
            if len(set(resources)) != len(resources):
                fail(f"{identifier}: duplicate power resources")
            if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_.-]*", identifier):
                fail(f"invalid profile identifier: {identifier}")
            if not re.fullmatch(r"\\(?:[A-Z_][A-Z0-9_]{0,3}\.)*[A-Z_][A-Z0-9_]{0,3}",
                                profile.get("device", "")):
                fail(f"{identifier}: expected an absolute ASL device path")
            leaves = profile.get("clocks")
            if not isinstance(leaves, list) or not leaves:
                fail(f"{identifier}: clocks must be a non-empty list")
            if any(not isinstance(key, str) for key in leaves):
                fail(f"{identifier}: clock keys must be strings")
            if len(set(leaves)) != len(leaves):
                fail(f"{identifier}: duplicate leaf clocks")
            for key in leaves:
                if key not in self.clocks:
                    fail(f"{identifier}: unknown leaf {key}")
                if "gate" not in self.clocks[key]:
                    fail(f"{identifier}: leaf {key} has no gate")

    @staticmethod
    def topological(dependencies, description):
        remaining = {key: set(value) for key, value in dependencies.items()}
        result = []
        while remaining:
            ready = sorted(key for key, deps in remaining.items() if not deps)
            if not ready:
                fail(f"{description}: cyclic dependencies: {sorted(remaining)}")
            result.extend(ready)
            for key in ready:
                del remaining[key]
            for deps in remaining.values():
                deps.difference_update(ready)
        return result

    def register_address(self, clock, block, collect=True):
        reg = clock[block]["register"]
        provider = self.providers[clock["provider"]]
        offset = integer(reg.get("offset"), 0, provider["size"] - 4,
                         f"{clock['key']}: {block} offset")
        address = provider["base"] + offset
        if address % 4 or address > 0xFFFFFFFFFFFFFFFC:
            fail(f"{clock['key']}: unaligned or invalid 32-bit register")
        if collect:
            self.registers.setdefault(address, set()).add(
                f"{clock['provider']}:{reg['symbol']}")
            namespace = self.providers[clock["provider"]]["asl_name"]
            self.register_paths.setdefault(address, set()).add(
                (namespace, name("R", offset // 4)))
        return address

    def gate_spec(self, key, collect=True):
        clock = self.clocks[key]
        gate = clock["gate"]
        mask = integer(gate.get("mask"), 1, 0xFFFFFFFF, f"{key}: gate mask")
        inverted = gate.get("inverted", False)
        if type(inverted) is not bool:
            fail(f"{key}: gate polarity must be boolean")
        return self.register_address(clock, "gate", collect), mask, inverted

    def protect_preserved_paths(self):
        specs = {key: self.gate_spec(key, False)
                 for key, clock in self.clocks.items() if "gate" in clock}
        aliases = {}
        for key, spec in specs.items():
            aliases.setdefault(spec, set()).add(key)

        # Protect every possible upstream route, including routes through aliases.
        pending = list(self.boundaries)
        while pending:
            key = pending.pop()
            upstream = set(parent_keys(self.clocks[key]))
            if key in specs:
                upstream.update(aliases[specs[key]])
            for parent in upstream - self.boundaries:
                self.boundaries.add(parent)
                pending.append(parent)

        protected = {}
        for key in self.boundaries:
            if key in specs:
                address, mask, inverted = specs[key]
                protected.setdefault(address, set()).add((mask, inverted))
        for key, (address, mask, inverted) in specs.items():
            for pmask, pinverted in protected.get(address, ()):
                if mask & pmask and (mask != pmask or inverted != pinverted):
                    fail(f"{key}: conflicting overlap with protected gate")

    def add_closure(self, key):
        if key in self.closure:
            return
        self.closure.add(key)
        if key not in self.boundaries:
            for parent in parent_keys(self.clocks[key]):
                self.add_closure(parent)

    def check_overlaps(self):
        gates = sorted(self.gates)
        for index, (address, mask) in enumerate(gates):
            for other_addr, other_mask in gates[index + 1:]:
                if address == other_addr and mask & other_mask:
                    fail(f"partially overlapping gates at 0x{address:X}")

    def nearest_gates(self, key):
        if key in self.boundaries:
            return set()
        if key in self.clock_gate:
            return {self.clock_gate[key]}
        result = set()
        for parent in parent_keys(self.clocks[key]):
            result.update(self.nearest_gates(parent))
        return result

    def resource_orders(self):
        dependencies = {gate: set() for gate in self.gates}
        for key, gate in self.clock_gate.items():
            for parent in parent_keys(self.clocks[key]):
                dependencies[gate].update(self.nearest_gates(parent) - {gate})
        # Preserve declared bus/interface-before-function ordering across profiles.
        for profile in self.profiles.values():
            previous = set()
            for key in profile["clocks"]:
                current = self.nearest_gates(key)
                for gate in current:
                    dependencies[gate].update(previous - {gate})
                previous.update(current)
        ordered = self.topological(dependencies, "physical gate ordering")
        orders = {}
        for gate in ordered:
            # Order zero is reserved for power domains, before every clock.
            orders[gate] = 1 + max((orders[p] for p in dependencies[gate]), default=0)
            if orders[gate] > 0xFFFF:
                fail("ResourceOrder exceeds 16 bits")
        return orders

    def field(self, key, block):
        addr = self.register_address(self.clocks[key], block, False)
        return self.register_field(addr)

    def register_field(self, address):
        namespace, field = self.register_names[address]
        return f"\\_SB.CCU0.{namespace}.REGS.{field}"

    def clock_path(self, key):
        clock = self.clocks[key]
        namespace = self.providers[clock["provider"]]["asl_name"]
        return f"{namespace}.{clock['asl_name']}"

    def build_profile_tree(self, identifier, profile):
        expansions = 0
        packages = set()

        def walk(pending, visited, gates, choices):
            nonlocal expansions
            expansions += 1
            if expansions > 8192:
                fail(f"{identifier}: mux decision expansion exceeds 8192 states; "
                     "split unrelated consumers or constrain supported board configurations")
            pending = list(pending)
            visited, gates = set(visited), set(gates)
            while pending:
                key = pending.pop(0)
                if key in visited or key in self.boundaries:
                    continue
                clock = self.clocks[key]
                if "mux" in clock:
                    mux = clock["mux"]
                    mux_id = (self.register_address(clock, "mux", False),
                              mux["shift"], mux["width"])
                    if mux_id not in choices:
                        cases = {}
                        # Revisit this node with a fixed selector before visiting its parent.
                        for selector in range(len(clock["parents"])):
                            child = walk([key] + pending, visited, gates,
                                         {**choices, mux_id: selector})
                            cases.setdefault(child, []).append(selector)
                        return MuxBranch(mux_id, tuple(
                            (tuple(selectors), child) for child, selectors in cases.items()))
                    selector = choices[mux_id]
                    if selector >= len(clock["parents"]):
                        return InvalidParent(f"reserved mux value for {key}")
                    parent = clock["parents"][selector]
                else:
                    parent = clock.get("parent")
                if not parent or parent.get("external") == "reserved_clk":
                    return InvalidParent(f"invalid parent for {key}")
                visited.add(key)
                if key in self.clock_gate:
                    gates.add(self.clock_gate[key])
                if "key" in parent:
                    pending.insert(0, parent["key"])
            result = ResourceList(tuple(sorted(
                gates, key=lambda gate: (self.orders[gate], self.gate_names[gate]))))
            packages.add(result)
            return result

        tree = walk(profile["clocks"], set(), set(), {})
        if not packages:
            fail(f"{identifier}: no valid resource closure")
        self.profile_stats[identifier] = (expansions, len(packages))
        return tree

    def emit(self):
        lines = [
            "/** @file",
            "  Generated K3 clock PowerResources. Do not edit manually.",
            "  SPDX-License-Identifier: BSD-2-Clause-Patent",
            "**/",
            "",
            "// Mux selectors MUST remain fixed after ACPI device initialization.",
            "// Never call these resources' _ON/_OFF directly from AML.",
            # Some board DSDTs omit display devices and their resources.
            *[f"External ({path}, PowerResObj)" for path in sorted({
                path for profile in self.profiles.values()
                for path in profile.get("power_resources", ())
            })],
            "Scope (\\_SB)",
            "{",
            "    Device (CCU0)",
            "    {",
            '        Name (_HID, "SPMT000C")',
            "        Name (_STA, Zero)",
            "        Mutex (CKMX, 0)",
        ]
        domains = sorted({path.split(".")[0] for path in self.gate_names.values()}
                         | {ns for ns, _ in self.register_names.values()})
        for domain in domains:
            lines.extend([
                "",
                f"        Device ({domain})",
                "        {",
                "            Name (_ADR, Zero)",
            ])
            registers = [(addr, field) for addr, (ns, field) in self.register_names.items()
                         if ns == domain]
            if registers:
                lines.extend([
                    "            Device (REGS)",
                    "            {",
                    "                Name (_ADR, Zero)",
                ])
                for address, field in sorted(registers):
                    operation = "M" + field[1:]
                    lines.extend([
                        f"                // {', '.join(sorted(self.registers[address]))}",
                        f"                OperationRegion ({operation}, SystemMemory, 0x{address:X}, 4)",
                        f"                Field ({operation}, DWordAcc, NoLock, Preserve)",
                        "                {",
                        f"                    {field}, 32",
                        "                }",
                    ])
                lines.append("            }")
            for gate in sorted(self.gates, key=lambda g: self.gate_names[g]):
                if self.gate_names[gate].split(".")[0] == domain:
                    self.emit_resource(lines, gate)
            lines.append("        }")
        self.emit_profiles(lines)
        lines.extend(["    }", "}", ""])
        return "\n".join(lines)

    def emit_resource(self, lines, gate):
        address, mask = gate
        inverted = self.gates[gate]["inverted"]
        field = self.register_field(address)
        expected = 0 if inverted else mask
        resource = self.gate_names[gate].split(".")[1]
        lines.extend([
            "",
            f"            // {', '.join(self.gates[gate]['keys'])}",
            f"            // MMIO 0x{address:X}, mask 0x{mask:X}; ResourceOrder {self.orders[gate]}",
            f"            PowerResource ({resource}, 0, {self.orders[gate]})",
            "            {",
        ])
        if gate == self.ufs_gate:
            lines.extend([
                "                // Reset once per AML namespace lifetime, as in the original UFSP.",
                "                Name (UFIN, Zero)",
            ])
        lines.extend([
            "                Method (_STA, 0, Serialized)",
            "                {",
            f"                    If (LEqual (And ({field}, 0x{mask:X}), 0x{expected:X}))",
            "                    {",
            "                        Return (One)",
            "                    }",
            "                    Return (Zero)",
            "                }",
        ])
        for method, enable in (("_ON", True), ("_OFF", False)):
            set_bits = enable != inverted
            op = "Or" if set_bits else "And"
            bits = mask if set_bits else mask ^ 0xFFFFFFFF
            lines.extend([
                f"                Method ({method}, 0, Serialized)",
                "                {",
                "                    Acquire (\\_SB.CCU0.CKMX, 0xFFFF)",
            ])
            if gate == self.ufs_gate and enable:
                ref_field = self.register_field(self.ufs_ref_register)
                lines.extend([
                    "                    // Keep the UFS reference source running before ACLK.",
                    f"                    Or ({ref_field}, 0x80000000, {ref_field})",
                    "                    Stall (1)",
                ])
            lines.append(
                f"                    {op} ({field}, 0x{bits:X}, {field})",
            )
            if gate == self.ufs_gate and enable:
                lines.extend([
                    "                    If (LEqual (UFIN, Zero))",
                    "                    {",
                    f"                        And ({field}, 0xFFFFFFFE, {field})",
                    "                        Stall (1)",
                    f"                        Or ({field}, One, {field})",
                    "                        Store (One, UFIN)",
                    "                    }",
                    "                    Stall (5)",
                ])
            lines.extend([
                "                    Release (\\_SB.CCU0.CKMX)",
                "                }",
            ])
        lines.append("            }")

    def emit_tree(self, lines, node, indent, power_resources=()):
        if isinstance(node, ResourceList):
            lines.extend([f"{indent}Return (Package ()", f"{indent}{{"])
            for resource in power_resources:
                lines.append(f"{indent}    {resource},")
            for gate in node.gates:
                lines.append(f"{indent}    \\_SB.CCU0.{self.gate_names[gate]},")
            lines.append(f"{indent}}})")
        elif isinstance(node, InvalidParent):
            lines.extend([
                f'{indent}Store ("K3 CCU: {node.reason}", Debug)',
                f"{indent}Return (Zero)",
            ])
        else:
            address, shift, width = node.mux
            mask = (1 << width) - 1
            lines.extend([
                f"{indent}// Mux: {', '.join(self.mux_keys[node.mux])}",
                f"{indent}Store (And (ShiftRight ({self.register_field(address)}, "
                f"{shift}), 0x{mask:X}), Local0)",
            ])
            for selectors, child in node.cases:
                for selector in selectors:
                    for key in self.mux_keys[node.mux]:
                        table = self.clocks[key]["parents"]
                        parent = table[selector] if selector < len(table) else None
                        target = next(iter(parent.values())) if parent else "reserved"
                        lines.append(f"{indent}// {key}: selector {selector} -> {target}")
                tests = [f"LEqual (Local0, {selector})" for selector in selectors]
                condition = tests[0]
                for test in tests[1:]:
                    condition = f"LOr ({condition}, {test})"
                lines.extend([f"{indent}If ({condition})", f"{indent}{{"])
                self.emit_tree(lines, child, indent + "    ", power_resources)
                lines.append(f"{indent}}}")
            lines.extend([
                f'{indent}Store ("K3 CCU: reserved mux at 0x{address:X} [{shift + width - 1}:{shift}]", Debug)',
                f"{indent}Store (Local0, Debug)",
                f"{indent}Return (Zero)",
            ])

    def emit_profiles(self, lines):
        lines.extend([
            "",
            "        Device (LIST)",
            "        {",
            "            Name (_ADR, Zero)",
        ])
        for identifier, profile in sorted(self.profiles.items()):
            _, packages = self.profile_stats[identifier]
            lines.extend([
                "",
                f"            // {identifier}: {profile['device']}; {packages} distinct resource lists",
                f"            Method ({profile['asl_method']}, 0, NotSerialized)",
                "            {",
            ])
            self.emit_tree(lines, self.trees[identifier], "                ",
                           profile.get("power_resources", ()))
            lines.append("            }")
        lines.extend(["        }", ""])
        lines.extend([
            "        Method (CKPR, 1, Serialized)",
            "        {",
            "            If (LNotEqual (ObjectType (Arg0), 2))",
            "            {",
            '                Store ("K3 CCU: CKPR expects a string identifier", Debug)',
            "                Return (Zero)",
            "            }",
        ])
        for identifier, profile in sorted(self.profiles.items()):
            lines.extend([
                f'            If (LEqual (Arg0, "{identifier}"))',
                "            {",
                f"                Return (\\_SB.CCU0.LIST.{profile['asl_method']} ())",
                "            }",
            ])
        lines.extend([
            '            Store ("K3 CCU: unknown CKPR identifier", Debug)',
            "            Store (Arg0, Debug)",
            "            Return (Zero)",
            "        }",
        ])


def main():
    directory = Path(__file__).resolve().parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--topology", type=Path, default=directory / "k3-clock-topology.yaml")
    parser.add_argument("--consumers", type=Path,
                        default=directory / "k3-clock-consumers.yaml")
    parser.add_argument("--output", type=Path,
                        default=directory.parent / "Common/Dsdt/ClockManager.asl")
    parser.add_argument("--check", action="store_true", help="verify output without writing")
    args = parser.parse_args()
    topology = load_yaml(args.topology)
    consumers = load_yaml(args.consumers)
    try:
        generator = Generator(topology, consumers)
        output = generator.emit()
        if args.check:
            if not args.output.exists() or args.output.read_text() != output:
                fail(f"{args.output} is not up to date")
        else:
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_text(output)
            print(f"generated {args.output}: {len(generator.gates)} PowerResources, "
                  f"{len(generator.profiles)} profiles, {len(output.encode())} ASL bytes")
            for identifier, (states, packages) in generator.profile_stats.items():
                print(f"  {identifier}: {packages} distinct resource lists, "
                      f"{states} generation states")
    except OSError as error:
        fail(str(error))


if __name__ == "__main__":
    main()
