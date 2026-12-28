# opendesk

A desktop as whoever works at it finds it: what is on it, what can be done with it, and how a person and an agent show each other what they mean.

A standard of [OpenLifa](https://github.com/openlifa). The specification, its operations as data in a C++ module, and the suite an implementation is held to. A draft.

[![spec](https://img.shields.io/badge/spec-0.1%20draft-blue)](SPEC.md)
[![code](https://img.shields.io/badge/code-Apache--2.0-green)](LICENSE)
[![text](https://img.shields.io/badge/text-CC%20BY--SA%204.0-lightgrey)](LICENSE-SPEC)

```json
{"op":"desktop.find","words":"notes"}
{"op":"desktop.request","window":3,"says":{"op":"describe"}}
{"op":"desktop.look_at","window":3,"why":"Two dates in it do not agree"}
```

| Path | What it holds |
|---|---|
| [SPEC.md](SPEC.md) | the specification (normative) |
| [src/opendesk.cppm](src/opendesk.cppm) | `opendesk`: the parts and the operations, each with its effect |
| [tests/cts/](tests/cts/) | the conformance suite, a package of its own (`opendesk-conformance`) |

## What it is not

- Not how a desktop looks: a picture shows nothing that cannot be asked, and how it shows it is the implementation's.
- Not a program's window: that is [opensal](https://github.com/openlifa/opensal)'s, and what it means is the program's.
- Not who may do what: that is decided by [openas](https://github.com/openlifa/openas).

## Build and test

```bash
mcpp test --workspace
```

## License

The code is [Apache-2.0](LICENSE), the specification's text [CC BY-SA 4.0](LICENSE-SPEC).
