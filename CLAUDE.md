<!-- OPENSPEC:START -->
# OpenSpec Instructions

These instructions are for AI assistants working in this project.

Always open `@/openspec/AGENTS.md` when the request:
- Mentions planning or proposals (words like proposal, spec, change, plan)
- Introduces new capabilities, breaking changes, architecture shifts, or big performance/security work
- Sounds ambiguous and you need the authoritative spec before coding

Use `@/openspec/AGENTS.md` to learn:
- How to create and apply change proposals
- Spec format and conventions
- Project structure and guidelines

Keep this managed block so 'openspec update' can refresh the instructions.

<!-- OPENSPEC:END -->

# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**cnettool** - A pure C network testing tool for Linux. No external dependencies, uses POSIX socket APIs.

## Build Commands

```bash
# Build
make

# Clean build artifacts
make clean

# View build options
make help
```

## Compiler Requirements

- **C99 standard**: `-std=c99`
- **No warnings allowed**: Build must complete with zero warnings

## Architecture

- **src/** - Source files
  - **main.c** - Entry point, version/help output
  - **cmd.c/h** - Command dispatch framework using function pointer tables
  - **json.c/h** - Lightweight JSON parser (hand-written, ~200 lines)
  - **config.c/h** - Configuration loader using JSON parser
  - **udp.c/h** - UDP subcommand (send functionality)
  - **tcp.c/h** - TCP subcommand placeholder

### Command Structure

```
cnettool <command> <subcommand> [options]
```

Commands register via `cmd_entry_t` struct with name, usage string, and handler function. The dispatch table in [cmd.c](src/cmd.c) routes to subcommand groups.

### JSON Parser

Minimal parser in [json.c](src/json.c) handles objects, arrays, strings, numbers, booleans, null. No escape sequence support - reads raw bytes in strings.

## Adding New Subcommands

1. Create `src/newcmd.c` and `src/newcmd.h`
2. Define handler: `int cmd_newcmd_xxx(int argc, char *argv[])`
3. Define command table: `const cmd_entry_t newcmd_cmds[] = {...}`
4. Update [cmd.c](src/cmd.c) to include the new header and dispatch logic
5. Add command description in root_cmds array

## Usage Examples

```bash
# Build and install
make && ./bin/cnettool udp send -d 192.168.1.1 -P 8080 -f payload.bin -n 100

# With config file
./bin/cnettool udp send -c examples/config.json

# Command help
./bin/cnettool udp send -h
```
