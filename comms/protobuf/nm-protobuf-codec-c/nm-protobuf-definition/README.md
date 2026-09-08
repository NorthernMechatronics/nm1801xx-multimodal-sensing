# NM Protobuf

## Introduction
This project implements a device agnostic messaging specification for all NM
reference applications.  The objective is to enable device firmware, mobile,
and server applications to communicate with each other using a single point of
truth.  [Protocol Buffer](https://protobuf.dev/) syntax `proto2` is used to
specify the messaging scheme.  While `proto3` and editions syntax are available,
`proto2` is used as it supports `extensions` that drastically simplifies embedded
system implementation (which relies on [nanopb](https://github.com/nanopb/nanopb)).
