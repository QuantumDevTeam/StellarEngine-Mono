<!-- Made from Docs/Engine/README.md by scripts/readme.ps1: edit that file, not this one -->
# StellarEngine

Licensed under PolyForm Noncommercial 1.0.0. See [LICENSE.md](LICENSE.md).

<img alt="StellarEngine" height="256" src="Shared/Branding/stellar_1x1.svg" width="256"/>

A hypermodular game engine: a minimal contractual kernel, a core over it, and modules that each do one thing and can be
taken out, replaced or reused in another product. See [the architecture](Docs/Engine/Architecture.md) and
[the design philosophy](Docs/Engine/DesignPhilosophy.md).

This repository is the mirror of the engine: every release of the orchestra, the core at the root and each module in
its folder, at the commits that make it. It is never worked in: every component lives in a repository of its own, and
each commit here is a snapshot of them. Issues and pull requests go to the repository of the component.

## What it is made of

StellarEngine 0.12.0

| Component | Version | Folder |
|---|---|---|
| [StellarEngine-Core](https://github.com/QuantumDevTeam/StellarEngine-Core) | 0.12.0 | the root |
| [Stellar.FileSystem](https://github.com/QuantumDevTeam/Stellar.FileSystem) | 0.11.1 | `modules/Stellar.FileSystem` |
| [Stellar.JobSystem](https://github.com/QuantumDevTeam/Stellar.JobSystem) | 0.11.0 | `modules/Stellar.JobSystem` |
| [Stellar.LoggingSystem](https://github.com/QuantumDevTeam/Stellar.LoggingSystem) | 0.11.1 | `modules/Stellar.LoggingSystem` |

`.orchestra` at the root says the same for the installer: the version of the orchestra and the commit of each
component.

## Installing

You need Git, the .NET 9 SDK (9.0.300 or later) and Visual Studio with the C++ workload. The installer checks all of
it, then installs the latest release: the core and every module at the commits of `.orchestra`, built on the machine.

```powershell
irm https://quantumdevteam.github.io/StellarEngine-Core/install.ps1 | iex
```

See [Installing](Docs/Engine/Install.md) for the options and [Setting up the machine](Docs/Engine/PostInstallSetup.md)
for what comes after.

## Documentation

The engine:

- [Installing](Docs/Engine/Install.md) and [the layout of an installation](Docs/Engine/Repository.md)
- [Architecture](Docs/Engine/Architecture.md) and [design philosophy](Docs/Engine/DesignPhilosophy.md)
- [Modules: how they are found, built, referenced and checked](Docs/Engine/Modules.md)
- [Marks](Docs/Engine/Marks.md), [writing the documentation](Docs/Engine/Documentation.md), [questions](Docs/Engine/FAQ.md)
- [Git policy](Docs/Engine/GitPolicy.md), [versioning](Docs/Engine/Versioning.md), [contributing](CONTRIBUTING.md)

The core: [its README](https://github.com/QuantumDevTeam/StellarEngine-Core#readme) and [its documentation](Docs/index.md).
Each module has its own README and `Docs/` in its folder under `modules/`.
