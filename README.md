# Wasm-based dApps for RAN programmability

This repository contains the implementation associated with the research paper:

> **Enabling Real-Time Programmability for RAN Functions: A Wasm-Based Approach for Isolated and Deterministic dApps**

**Authors:**
João Paulo Esper, Yure Freitas, Pedro Souza, Bruno Silvestre, João F. Santos, Alexandre Huff, Cristiano Both, Kleber Cardoso

**Status:** The paper is currently under review. However, the [arXiv version is available at this link](http://arxiv.org/abs/2603.17880).

---

## Overview

This project implements a **WebAssembly (Wasm)-based framework for programmable RAN functions**, enabling the deployment of **isolated and deterministic distributed applications (dApps)** directly within the network infrastructure.

The system leverages:

* **WebAssembly (Wasm)** for portable and secure execution
* **WASI SDK** for compiling Wasm modules
* **ASN.1 tools** for protocol structure generation
* **Rust-based runtime** for executing Wasm components

The goal is to provide a **robust and efficient platform for real-time network programmability**, particularly targeting programmable **Radio Access Network (RAN)** environments.

---

## Wasm Architecture and Operation

<p align="center">
  <img src="figs/arch.png" alt="Wasm-based dApp architecture" width="700"/><br>
  <em>Figure: Our architecture to secure the operation of dApps deployed on the RAN functions, leveraging Wasm to provide isolation and deterministic performance, while running on top of existing frameworks for creating dApps.</em>
</p>

The Wasm architecture consists of three key components: the module, the runtime, and the host environment, as illustrated in the top portion of the figure. Together, these components define a layered execution model that enables secure, portable, and controlled execution of dApps within the O-RAN system.

The Wasm module represents the deployable unit of a dApp and encapsulates its business logic, internal state, and configuration procedures. As shown in the figure, each module includes elements such as setup and configuration routines, an E3 manager, and the dApp-specific control logic. The module is a portable binary format that is independent of the underlying hardware and operating system, enabling consistent execution across heterogeneous O-Cloud environments. Importantly, modules do not have direct access to system resources. Instead, they expose and consume functionalities strictly through a well-defined interface, which specifies the functions they export to and import from the host. This design enforces a clear separation between application logic and system-level capabilities, while also enabling safe interaction with external components such as the Near-RT RIC and RAN functions.

The Wasm runtime is responsible for loading, validating, instantiating, and executing Wasm modules inside a secure sandbox. It ensures that each module runs in an isolated execution context with its own linear memory space, preventing unintended interference between co-located dApps. As illustrated in the figure, it acts as the bridge between the Wasm module and the underlying system, providing controlled access to external resources and domain-specific capabilities. It defines the set of host functions that modules are allowed to invoke, including not only generic system services such as networking, file I/O, and timers, but also O-RAN-specific interfaces exposed through the E3 API layer. As shown in the figure, the runtime integrates with the E3 agent, enabling dApps to interact with RAN functions by exposing metrics (e.g., RAN measurements and IQ samples) and allowing control actions (e.g., modifying RAN parameters or dApp configurations). Therefore, the Wasm runtime serves as a policy enforcement layer and a resource manager, governing access control, authentication, and authorization, while also regulating resource utilization to ensure fairness and system stability.

From a system perspective, these components collectively enable a clean separation of concerns: modules focus on application logic, and the runtime ensures safe, deterministic execution while mediating all interactions with external systems. This architecture allows Wasm-based dApps to be deployed without introducing additional RIC layers, while still providing strong isolation, portability, and fine-grained control over resource access, making it well-suited for real-time and multi-tenant O-RAN environments.

## Coexistence of Multiple Wasm-based Applications

When a Wasm module is deployed, the runtime binds it to the host functions. All module external interactions, e.g., message reception, control command issuance, or measurement storage, must cross these predefined interfaces. These interfaces can enforce strict capability-based isolation, allowing the runtime to impose access policies on modules, sockets, files, or system calls. In the current implementation, we decided not to implement any access control, leaving this for future work.

In the architecture shown in the figure, this interaction follows a well-defined execution flow. Each dApp, encapsulated as a Wasm module within the sandbox, executes its business logic and communicates with the E3 Agent via network I/O capabilities exposed by the runtime. Initially, the dApp performs a setup and configuration phase through its E3 Manager, issuing E3 Setup and Subscription requests to register with the E3 Agent. Once registered, the dApp enters its control loop, where it continuously receives RAN measurements (e.g., metrics and IQ samples), processes them within its isolated execution context, and generates control, report, or query messages.

All communication between the dApp and the RAN functions is mediated by the E3 Agent, which acts as the central coordination point. The E3 Agent translates dApp-level operations into actions on the underlying RAN functions, such as modifying control parameters or exposing measurements. At the same time, it enables interaction with external entities, such as xApps in the Near-RT RIC, through the E2 Termination, effectively bridging real-time dApps with higher-level control loops. This design ensures that dApps do not directly interact with RAN internals, but instead operate through a controlled and observable interface.

From a system perspective, the Wasm runtime exposes only a minimal set of capabilities required for this interaction, primarily network I/O and timing primitives. This is sufficient because all domain-specific functionality, such as accessing RAN metrics or issuing control commands, is abstracted through the E3 interface and handled externally by the E3 Agent. As a result, Wasm modules remain lightweight and self-contained, requiring only the necessary dependencies (e.g., ASN.1 encoding/decoding libraries) to interpret and generate protocol messages.

To prevent resource exhaustion from individual modules, Wasm incorporates execution metering, known as gas, to track instruction counts and constrain each module’s execution time or computational cost. In practice, this enables fine-grained control over CPU usage, allowing the runtime to assign execution budgets to each dApp and suspend execution when limits are exceeded. As demonstrated in the paper, this mechanism effectively mitigates the impact of misbehaving or malicious dApps, preventing them from monopolizing shared resources.

Together, these mechanisms enable multiple dApps to run concurrently within the same RAN function while preserving strong isolation, fault containment, and predictable performance. By combining capability-based access control, mediated communication through the E3 Agent, and fine-grained resource metering, the architecture ensures that third-party applications can safely participate in real-time control loops without compromising the stability or security of the underlying RAN system.

## Tested environment

The implementation has been tested with the following environment:

| Component | Version              |
| --------- | -------------------- |
| OS        | Ubuntu 22.04 LTS     |
| WASI SDK  | 25.0                 |
| Rust      | Stable               |
| ASN1C     | Nokia ASN.1 compiler |

The code may work on other Linux distributions, but **compatibility is only guaranteed for Ubuntu 22.04**.

---

## Repository structure

```
runtime/        Rust-based Wasm runtime
Makefile        Wasm build system
```

---

## Getting started

### Installing the required packages

```bash
sudo apt update

sudo apt install \
    curl \
    build-essential \
    autoconf \
    automake \
    libtool \
    bison \
    flex \
    wget \
    git \
    unzip
```

---

### Installing Eigen

This project requires **Eigen**, please refer to https://gitlab.com/libeigen/eigen.

Here is how to download Eigen version 5.0.1. **Please, keep the files inside the root directory of this project.**

```bash
cd paper-JYPBJACK-2026/
wget https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.zip
unzip eigen-5.0.1.zip && mv eigen-5.0.1 eigen && rm eigen-5.0.1.zip
```

---

### Installing ASN.1 compiler (asn1c)

This project requires the **Nokia ASN.1 compiler**.

```bash
cd /tmp

git clone https://github.com/nokia/asn1c
cd asn1c

test -f configure || autoreconf -iv

./configure --prefix=/opt/asn1c

make
sudo make install
```

The compiler will be installed at:

```
/opt/asn1c
```

---

### Installing WASI SDK

Download and extract the **WASI SDK**.

```bash
cd /opt

sudo wget https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-25/wasi-sdk-25.0-x86_64-linux.tar.gz

sudo tar -xvf wasi-sdk-25.0-x86_64-linux.tar.gz
```

The SDK will be installed at:

```
/opt/wasi-sdk-25.0-x86_64-linux
```

### Installing Rust

This project requires the Rust toolchain. Rust can be installed using
**rustup**, the official Rust installer and version manager.

Please refer to the official Rust documentation:\
https://rust-lang.org/tools/install

At the time of writing, Rust can be installed with the following
command:

``` bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
```

After the installation completes, load the Rust environment variables
into your current shell:

``` bash
. "$HOME/.cargo/env"
```

---

## Building the runtime

The runtime responsible for executing Wasm modules is implemented in **Rust**.

Compile it with:

```bash
cd paper-JYPBJACK-2026/
cd runtime
cargo build --release
```

The compiled binaries will be available in:

```
runtime/target/release
```

---

## Compiling the Wasm Spectrum Sharing dApp

After installing all required dependencies, compile the WebAssembly
implementation using the `Makefile` located in the project root
directory.

Run the following command:

``` bash
cd paper-JYPBJACK-2026/
make clean wasm \
ASN1C_PATH=/opt/asn1c \
WASI_SDK_PATH=/opt/wasi-sdk-25.0-x86_64-linux
```

Where:

-   `ASN1C_PATH` specifies the installation directory of the **asn1c
    compiler**.
-   `WASI_SDK_PATH` specifies the installation directory of the **WASI
    SDK** used to compile WebAssembly modules.

This command will:

1.  Clean any previous build artifacts.
2.  Compile the Spectrum Sharing dApp source code.
3.  Generate the **WebAssembly module** used by the runtime.

The resulting WebAssembly binary will be generated at:

    src/spectrum.wasm

This file is the **runtime module** that implements the Spectrum Sharing
dApp logic.

---

## Running the Wasm Spectrum Sharing dApp

After compiling, the Wasm Spectrum Sharing dApp can be executed with:

``` bash
cd runtime
./target/release/runtime ../src/spectrum.wasm
```

For more information on how to build the OAI enviroment, please refer to: https://openrangym.com/tutorials/dapps-oai

More specifically, please refer to the steps “Setting Up the gNB” and “Running the Example”.

Also, please note that our Wasm-based dApp utilizes the [Nokia's ASN.1 compiler](https://github.com/nokia/asn1c), while the OAI enviroment from OpenRAN Gym may use a different version.

## Citation

Please do not forget to cite our paper! :)

```
@misc{esper2026enablingrealtimeprogrammabilityran,
      title={Enabling Real-Time Programmability for RAN Functions: A Wasm-Based Approach for Robust and High-Performance dApps}, 
      author={João Paulo Esper and Yure Freitas and Pedro Souza and Bruno Silvestre and Joao F. Santos and Alexandre Huff and Cristiano Both and Kleber Cardoso},
      year={2026},
      eprint={2603.17880},
      archivePrefix={arXiv},
      primaryClass={cs.NI},
      url={https://arxiv.org/abs/2603.17880}, 
}
```

---

## License

This project is licensed under the **MIT License**.

## Contact us

If you would like to contact us to contribute to this project, ask questions or suggest improvements, feel free to e-mail us at: joaopauloesper@discente.ufg.br
