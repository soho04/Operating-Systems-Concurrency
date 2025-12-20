# Event-Driven System in C


## Overview
This project, developed in C, implements a simulated operating system. The system models core operating system concepts such as **process scheduling**, **event handling**, **inter-process communication**, and **system state management** within a simulation environment.

The implementation explores explores different synchronisation strategies i.e. **blocking** and **non-blocking queues**. A dedicated simulator coordinates event generation and execution, while modular components handle evaluation, logging and environment configuration.

The project places emphasis on modularity, concurrency, and systems-level programming, providing insight into how operating system components interact.

## Modules

### coursework.c
Acts as the boot sequence of the simulated operating system. This module initializes the runtime environment, configures system parameters, creates core components (queues, event sources, simulator), and starts the simulation loop. It is responsible for orderly startup and shutdown of the system.

### simulator.c

### event_source.c

### event_source.c

### blocking_queue.c

### non_blocking_queue.c

### evaluator.c

### environment.c

### logger.c

### utilities.c



## Features
* Blocking & Non-blocking queue implementation
* Simulation engine
* Modular evaluator for events processing
* Linked list data structure

## Learning Outcomes
* C programming
* Blocking vs non-blocking synchronisation
* Modular development
* Concurrency, scheduling, and optimisation
* Debugging


