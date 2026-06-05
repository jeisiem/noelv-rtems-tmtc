# icusw

RTEMS application for a NOEL-V based platform. The application supports the reception and sending of different types of telecommands and telemetry, periodic housekeeping, a System Data Pool, a TM/TC memory pool, a UART data link layer, a UART driver adapted to the RTEMS I/O manager, MASSIVA validation, and execution on the Spike simulator or on the Digilent Arty A7 board.

## Introduction

Periodic tasks are the basis for many procedures executed in a real-time embedded system. In the case of satellite systems, one of the most relevant periodic tasks is the so-called housekeeping task. This task is in charge of performing a periodic sampling of a set of mission parameter values, such as the battery voltage, the temperature of the different components, or the status of various mission-specific sensors. These parameter values are stored in a centralized repository known as the System Data Pool (SDP), a common design pattern in satellite on-board software.

The sampling period is itself a mission parameter. In addition, the housekeeping task is responsible for periodically generating telemetry with the current values of the parameters stored in the System Data Pool.

The application includes the necessary code to handle telecommands. The telecommands are handled by a task called manager. This task is in charge of processing the received telecommands and, if necessary, directly executing the appropriate operations or delegating the execution of the telecommands to other system tasks such as the housekeeping task.

A second high-priority task, called TC_RX, performs the reception of the telecommands. In its final form, this task manages the reception, through the telemetry/telecommand communication channel (TM/TC channel), of the bytes that form the telecommands and of storing them temporarily in a memory buffer. When the task completes the reception of a telecommand, it sends it to the manager task for further processing and prepares for the eventual reception of the next telecommand.

## Application Organization

The source tree is organized around application code, drivers, services, public headers, and RTEMS tasks.

```text
app/
	Application software initialization.

drivers/
	Low-level GPIO functions, low-level UART functions, and the RTEMS UART driver.

include/
	Configuration parameters, task declarations, service declarations, driver declarations,
	and shared data types.

services/
	System Data Pool, TM/TC pool, TM/TC channel, serialization, CRC, PUS packet formatting,
	delay support, and UART RX queue.

tasks/
	Housekeeping task, manager task, and telecommand reception emulator.
```

A design pattern widely used in this type of system is that the initial task is only in charge of the application software initialization. When the initialization is finished, it eliminates itself from the system to give way to the rest of the tasks. The Init task is executed with the highest priority level by default. This allows the task to run continuously without being preempted, as it creates the rest of the tasks.

RTEMS provides two basic primitives to launch the execution of a new task. The first one, `rtems_task_create()`, allows creating a new task within the system. This primitive only creates the task, which remains in the dormant state, i.e., outside the task schedule. For the system to be able to execute the new task, it is necessary to activate it. For this purpose, RTEMS provides the primitive `rtems_task_start()`.

## Housekeeping

Every second, the housekeeping task simulates the reading of different sensors and stores the sampled values into the System Data Pool. Specifically, the application emulates the reading of 16 sensors. The first four correspond to the current values of the switches installed on the Arty A7 simulated board. The value of these switches, open or closed, is obtained directly through the General-Purpose Input/Output (GPIO) controller. The value of the rest of the sensors is simulated using a random number generation function.

The task sets a period multiple of one second in which a telemetry is generated with the current values of the parameters retrieved from the System Data Pool.

The housekeeping task is executed with a period of 1 second. Thus, the behavior of the task is as follows: first, the task executes the assigned operations, and after finishing them, it blocks waiting until the next iteration.

Service 3 allows managing different aspects related to the telemetry system. The application supports two subservices: 25 and 31.

The housekeeping subsystem monitors the state of numerous variables. These variables are grouped into structures according to their type, function, or what they represent. Each of them is assigned a unique identifier. This distinction allows setting different monitoring parameters for each of them.

The application implements a single structure that incorporates the parameters stored in the System Data Pool. This structure has as identifier the value 0.

## Telecommand Handling

To avoid the limitations resulting from the message queuing mechanism's design and improve the application's overall performance, the messages exchanged by the tasks do not contain all the bytes that form the telecommand content but only a descriptor. This descriptor references a global memory block that contains the telecommand data. The memory to hold the bytes that make up the telecommands is taken directly from a memory pool.

In real-time systems, dynamic memory mechanisms are strongly discouraged because they are an undesirable source of indeterminism. In certain situations, however, it is necessary to keep objects in memory that are used temporarily and at different points in the application code. In these cases, memory pools are mainly used. This dynamic memory management mechanism allows the temporary allocation and subsequent release of fixed-size memory blocks.

A memory pool allows making a dynamic reservation of memory blocks of a specific fixed size. The application defines a single memory pool that contains memory blocks of 256 bytes. These blocks hold the bytes of the telecommands that are received and processed by the application and the telemetry packets generated during execution.

The memory pool is managed through an interface of three functions:

```text
init_tmtc_pool()
tmtc_pool_alloc()
tmtc_pool_free()
```

The first function initializes the internal structures of the memory pool. This function must be called only once, before any memory pool allocation. The allocation function returns the address of the reserved block or `NULL` if there is no free memory block in the pool at the time of the request. The release function frees a previously reserved memory block.

## Packet Utilization Standard Services

The Packet Utilization Standard (PUS) defines a set of services that allow the operation of on-board systems. Each service incorporates a set of telecommands and telemetries with specific semantics and parameters whose type and number depend on the procedures to be performed.

The PUS standard identifies different types of general services that space applications can implement. In addition to these general services, specific services can be implemented for each mission to manage the particular operations of the mission. The application partially implements the following services:

| Service type name | Service ID |
| --- | --- |
| Request verification | 1 |
| Housekeeping | 3 |
| Test | 17 |

The first of these services includes a set of telemetries that allow sending information regarding the progress of the execution of a telecommand. The second service incorporates functions related to housekeeping. Finally, the third one is a testing service, facilitating validation operations to ensure the system is functioning correctly.

Each of these services, in turn, defines a set of subservices that uniquely identify the various types of telecommand and telemetry.

## Request Verification Service

Subservice 1 is used to indicate that a received telecommand has been accepted and the system is ready to execute it. The telemetry data sent contains the Packet ID and the Packet Sequence Control fields of the telecommand that has been accepted.

```text
TM[1,1] successful acceptance verification report.
```

Subservice 2 is used to indicate that a received telecommand has been rejected, and the system has not proceeded with its execution. The causes for rejection handled by the application are:

```text
2 - Incorrect CRC.
3 - Illegal packet type.
4 - Illegal packet subtype.
```

Incorrect CRC is generated when the Cyclic Redundancy Check (CRC) calculated by the application does not match the value of the Packet Error Control field of the received telecommand. In this case, the telemetry data sent includes, in addition to the Packet ID field and the Packet Sequence Control field of the telecommand being rejected, the type of error, as well as the values of the calculated CRC and the Packet Error Control of the received telecommand.

Illegal packet type occurs when the received telecommand is associated with a service not supported by the application. Illegal packet subtype is generated when a telecommand has been received whose service type corresponds to one of the supported types but whose service subtype is not included within the allowed subtypes.

```text
TM[1,2] failed acceptance verification report.
```

Subservice 7 is used to indicate that a received telecommand has been successfully executed. The telemetry data sent contains the Packet ID field and the Packet Sequence Control field of the telecommand that has been executed.

```text
TM[1,7] successful completion of execution verification report.
```

Subservice 8 is used to indicate that a received telecommand could not be executed properly. The causes of the error can be multiple, including an erroneous parameter value or the impossibility of carrying out the requested action with the current configuration.

```text
TM[1,8] failed completion of execution verification report.
```

## Housekeeping Service

Subservice 25 corresponds to the telemetry packet that reports the value of the housekeeping parameters of a given structure. The application generates a single report corresponding to the only structure it manages. This report contains the latest values of the 16 housekeeping parameters retrieved from the System Data Pool.

```text
TM[3,25] housekeeping parameter report.
```

The data includes the structure identifier, 0, followed by the values of the 16 fields.

Subservice 31 is a telecommand that allows modifying the period of the report packets with the telemetry values, i.e., the interval between two successive generations of the telemetry packet `TM[3,25]`. The first field is the structure identifier, in this case the only valid value is 0, while the second corresponds to the new telemetry generation interval `TM[3,25]`.

```text
TC[3,31] modify the collection interval of housekeeping parameter report structures.
```

## Test Service

The test service allows carrying out several testing procedures. This service is used to implement an I-am-alive connection test in the application. This test is based on sending a telecommand packet that causes the receiving system to automatically generate a telemetry packet to prove that the connection is working.

`TC[17,1]` represents a request to validate the connection to the on-board system. When the system receives this telecommand, it responds with a `TM[17,2]` telemetry to indicate that the link is working correctly. The telecommand does not include any application data.

```text
TC[17,1] perform an are-you-alive connection test.
```

`TM[17,2]` responds to a `TC[17,1]` telecommand. The telemetry responds to a request to validate the connection status with the on-board system. The telemetry does not include any source data.

```text
TM[17,2] are-you-alive connection test report.
```

## Data Link Layer

To facilitate data transfer over the UART interface, the application defines a data link layer. This layer implements a simple protocol for transferring complete telemetry and telecommand packets. The protocol is based on the definition of a frame.

Each frame sent begins with a syncword that identifies the start of the packet transfer. This type of synchronization facilitates sending packets over serial interfaces, allowing both the receiver and a possible DMA controller to identify the start of each packet easily. In this case, the syncword consists of a fixed sequence of 4 bytes whose values are:

```text
0xBE 0xBA 0xBE 0xEF
```

Then, the next two bytes of the frame indicate the size of the data to be sent. After the header, all the bytes that make up the telemetry or telecommand packet are sent sequentially.

The size field of the header is encoded in big-endian format.

The channel through which telemetry is sent is implemented as a shared resource. A mutex semaphore controls the access to the channel in mutual exclusion and avoids possible interference in sending telemetry packets, guaranteeing that, once the sending of a packet has started, all the bytes of the packet are transferred sequentially.

## UART Driver

The UART driver implementation is adapted to the device-independent Input/Output (I/O) software layer provided by the RTEMS I/O manager. This independent layer provides a common interface for accessing character-mode devices from the application software. Once the driver is registered, application tasks can access device driver operations using the basic POSIX primitives for file management, i.e., `open()`, `read()`, `write()`, etc.

RTEMS drivers that use the device-independent I/O software have to implement a reduced set of functions with specific semantics:

| Function | Semantics |
| --- | --- |
| `initialize` | Performs the configuration of the devices managed by the driver. |
| `open` | Activation of a device. |
| `close` | Deactivates a device. |
| `read` | Reads one or more bytes from a device. |
| `write` | Writes one or more bytes to the device. |
| `control` | Modification of parameters. |

RTEMS organizes the various device drivers through the Device Driver Table. Each entry in the table contains a driver descriptor. A driver descriptor is a structure containing the addresses of the driver management functions.

Device identification is made through a mechanism based on two values called major number and minor number. The major number identifies the type of device and, therefore, the driver to be used for its management. Each driver has a unique major number assigned to it. The same driver can manage more than one device of the same type. All these devices share the same major number but have a unique minor number that allows identifying the device within the list of devices managed by the driver.

The device-independent layer also provides a naming system that allows associating a string of characters with the pair, major and minor, corresponding to the device. This association is done through the `rtems_io_register_name()` system call. Once the registration is done, the application software can manage the device using the regular POSIX library functions for file management.

The registered UART device name is:

```text
uart0
```

To support the reception of characters whose arrival frequency may exceed the frequency with which the application software can handle them, a FIFO queue is implemented. The interrupt handler does the reception of the characters. The handler is executed each time a new character is inserted into the UART's hardware FIFO. This routine is responsible for copying the characters from the hardware FIFO to the software FIFO queue. The task that receives the characters using the driver's `read` primitive extracts the characters directly from this queue.

If the queue is empty, the driver blocks the task until the arrival of new characters using a binary semaphore. The interrupt service routine releases the semaphore once new characters are received.

## MASSIVA

Verification and validation processes of space systems require exhaustive ground testing using customized equipment called Ground Support Equipment (GSE). Typically, the GSE consists of specific hardware with a harness compatible with the device under test and specialized software called Ground Support Software (GSS). This software controls the hardware, monitors the system activities, and may execute validation procedures, generating reports for system verification.

MASSIVA is a GSS that was developed by the Space Research Group of the University of Alcala (SRG-UAH) to support the development of the Instrument Control Unit (ICU) of the Energetic Particle Detector (EPD) instrument of the Solar Orbiter mission. MASSIVA is a highly configurable tool that facilitates the definition and execution of test procedures. It relies on available operating system drivers and supports different communication interfaces.

The validation tests configure the sending of specific telecommands and determine the expected telemetries after the sending. This way, MASSIVA can automate the validation process, executing the different tests by sending the defined telecommands and checking the correct reception of the expected telemetry packets.

The telemetry panel `TM[3,25]` shows the values included in the last `TM[3,25]` telemetry packet received. The elapsed-time box shows the time elapsed in seconds between the reception of the last two `TM[3,25]` telemetry packets. This value must match the current interval configured in the application.

To run all the tests in sequence, select the first of them, `TC_17_1`, in the validation tests view and click the `Load + Launch ALL` button. After confirming the operation in the next dialog box, MASSIVA executes the complete test sequence. If all tests are successfully executed, the message `All Test Procedures ended` appears on a green background at the bottom of the main window.

For the Spike simulator to connect properly with MASSIVA, it is necessary to start MASSIVA before launching the simulator.

## Building the Application

The expected Eclipse project type is `Executable` and `Empty Project`, using the `Cross GCC` toolchain.

The expected cross-compiler values are:

```text
Cross compiler prefix: riscv-rtems5-
Cross compiler path: /opt/rtems-noel-1.0.4/bin
```

The simulator compiler flags are:

```text
--pipe -march=rv32im -mabi=ilp32 -B/opt/rtems-noel-1.0.4/kernel/riscv-rtems5/spike32im/lib/ -specs bsp_specs -qrtems -c
```

The simulator linker flags are:

```text
--pipe -march=rv32im -mabi=ilp32 -B/opt/rtems-noel-1.0.4/kernel/riscv-rtems5/spike32im/lib/ -specs bsp_specs -qrtems -Wl,--gc-sections
```

The simulator UART interrupt vector is:

```c
#define UART_RX_IRQ_NUMBER 0x3
```

## Running the Application in the Simulator

To launch MASSIVA:

```bash
massiva
```

To run the simulator using the shell script, enter the following command from the project root:

```bash
./run.sh
```

This script launches the Spike simulator and tells it to run the main project's binary.

The simulator must be executed after MASSIVA has been started.

## The Board

The Arty A7 development board is a platform designed by Digilent and based on the Xilinx Artix-7 FPGA. The board features a general-purpose input/output (GPIO) interface physically connected to a collection of LEDs, switches, and buttons.

The board deploys a System-on-Chip (SoC) featuring a 32-bit NOEL-V CPU core included with the GRLIB provided by Frontgrade Gaisler. Together with the CPU, the SoC deploys the Gaisler GPIO controller (GRGPIO) that allows getting the state of the buttons and switches.

`SW3` is not connected to the GRGPIO port. This switch selects the end of the connection established through the FTDI USB interface. It is necessary at all times not to change the position of the `SW3` switch to ensure that GRMON can connect through the Digilent Adept 2 driver.

The board is physically connected through the FTDI USB-UART bridge. Loading and execution of the program on the board are managed using Frontgrade Gaisler's GRMON debugging tool.

## Board Build

The addresses of the RAMs in the simulator and the development board do not coincide. In the simulator, the starting address of the RAM is `0x40000000`, while, on the board, the RAM starting address is `0x00000000`. Thus, to link the executable program at the correct addresses, it is necessary to modify the path of the linking script passed to the compiler.

The board compiler flags are:

```text
--pipe -march=rv32im -mabi=ilp32 -B/opt/rtems-noel-1.0.4/kernel/riscv-rtems5/noel32im/lib/ -specs bsp_specs -qrtems -c
```

The board linker flags are:

```text
--pipe -march=rv32im -mabi=ilp32 -B/opt/rtems-noel-1.0.4/kernel/riscv-rtems5/noel32im/lib/ -specs bsp_specs -qrtems -Wl,--gc-sections
```

The RTEMS console driver, when executed on the board, uses the UART for inputting and outputting messages. Thus, to use the UART to transfer and receive telemetry and telecommands, the console driver must be disabled:

```c
#define CONFIGURE_APPLICATION_DOES_NOT_NEED_CONSOLE_DRIVER
```

The UART controller deployed on the board uses a different interrupt vector than the one used by the equivalent simulator controller. Specifically, the interrupt vector on the board is `0x1` instead of `0x3` in the simulator.

The board UART interrupt vector is:

```c
#define UART_RX_IRQ_NUMBER 0x1
```

## Configuring MASSIVA for the Board

In its initial configuration, MASSIVA uses a socket-based interface to connect to the simulator. For board execution, MASSIVA must connect to the board via the FTDI USB interface.

The board driver creates a serial terminal-typed device named:

```text
/dev/ttyUSB1
```

This device allows MASSIVA to receive telemetries by executing read operations on the file and to send telecommands by running write operations on the file. The `/dev/ttyUSB1` file appears only after connecting the board.

The MASSIVA configuration file needed to use the external USB connection is:

```text
uart_config.xml
```

The loopback connection configuration file is:

```text
uart_loopback_config.xml
```

## Launching GRMON

GRMON is a debug monitor software developed by Frontgrade Gaisler. It provides users with a command-line interface for system inspection, memory manipulation, and program execution control, enabling developers to efficiently debug and diagnose issues in their hardware and software systems.

RTEMS expects a Devicetree structure in a specific memory location, i.e., at the top of the stack. Since the program is loaded directly into memory using GRMON, the structure must be preloaded from a binary file in RAM.

From the project root, launch GRMON:

```bash
grmon -digilent
```

Inside GRMON, load the Devicetree file:

```text
grmon4> dtb arty_a7_noel.dtb
```

Load the program:

```text
grmon4> load Board/icusw
```

Launch the program:

```text
grmon4> run
```

Once launched, the program and the board can be used through MASSIVA. The status of the switches is reported in the first housekeeping parameters. To stop execution, press `Ctrl + C` from the shell where GRMON is running.

To exit GRMON:

```text
grmon4> quit
```

## Target Summary

| Target | BSP path | UART RX interrupt vector | MASSIVA connection | Executable |
| --- | --- | --- | --- | --- |
| Spike simulator | `spike32im` | `0x3` | Socket-based interface. | `Debug/icusw` |
| Arty A7 board | `noel32im` | `0x1` | `/dev/ttyUSB1` through `uart_config.xml`. | `Board/icusw` |

## Notes

The active binary must be rebuilt after changing target-specific configuration.

Generated build output is not source code and should not be edited manually.

The UART is used to transfer and receive telemetry and telecommands, so the console driver is disabled in the final board configuration.