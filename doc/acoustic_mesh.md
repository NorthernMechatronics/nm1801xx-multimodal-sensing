# Listening at the Edge: Real-Time Acoustic Detection and Long-Range Mesh Networking on the NM1801xx

## Abstract

Many of the places where an acoustic event matters most — a national forest, a rail platform,
a grazing range, an unmanned pipeline right-of-way — are exactly the places where power and
connectivity are hardest to come by. A useful acoustic sensor for these environments has to do
three things at once: listen continuously for months or years on a battery, decide on its own
whether what it heard matters, and get that decision out over distances that consumer wireless
protocols were never built to cover. This whitepaper describes a reference application built on
Northern Mechatronics' NM1801xx module that does exactly this, using on-device digital signal
processing (DSP) and TensorFlow Lite for Microcontrollers (TFLite Micro) to recognize acoustic
signatures, and the module's SX1262-based MeshConnect long-range mesh network to report them.

## 1. Real-World Problems That Need Acoustic Detection in Remote, Low-Power Environments

### Wildfire early detection in remote forests and reserves

Wildfires are often first audible before they are visible from a road, a tower, or a satellite
pass — the crackle and roar of combustion has a distinct acoustic texture. Northern Mechatronics
has field-tested an acoustic wildfire-detection model built on this same DSP-plus-TFLite-Micro
pipeline, deployed on sensor nodes scattered through forest terrain with no cellular coverage and
no fixed power. In this setting, a sensor node has to run for months or years on a battery (often
supplemented by a small solar panel), and a detection has to reach a ranger station or gateway
that may be many kilometers away, likely beyond line-of-sight of any single radio hop. A
multi-hop, low-power mesh network is the only practical way to move that alert out of the woods
in near real time.

### Public safety: gunshot and impulsive-threat detection in public facilities

Train stations, airports, transit hubs, stadiums, and schools share a common challenge: they are
large, often partly outdoor or semi-enclosed spaces where a life-safety event needs to be
detected and acted on in seconds, without relying on a human to notice and report it. The
reference application included in this repository ships with a demo acoustic model trained on
hand-clapping sounds, deliberately chosen as a safe, repeatable stand-in for the sharp, impulsive
acoustic signature of a gunshot — it lets the detection pipeline be developed, tested, and
demonstrated without needing a firearm on a test bench. The same architecture that recognizes a
hand clap is the architecture that would recognize a gunshot: a short, high-energy, broadband
transient. Deploying a network of such sensors across a facility means many battery-powered nodes
that need reliable coverage indoors and out, and a low tolerance for false alarms driving up
inference cost.

### Supporting examples

- **Remote industrial asset monitoring** — compressors, pumps, and pipeline equipment often sit
  far from cellular coverage; acoustic signatures of bearing wear, cavitation, or gas leaks can be
  recognized on-device and reported over a mesh network back to a site office.
- **Agricultural and livestock monitoring** — predator sounds or animal distress calls across a
  large ranch or rangeland, where the sensing area vastly exceeds the range of Wi-Fi or BLE and
  cellular backhaul is unreliable or absent.

Each of these scenarios shares the same three constraints: no dependable grid power or cellular
network, a requirement for long-range communication that can hop across many nodes, and a need
for the sensor itself — not a cloud service — to decide whether an event is worth reporting.

## 2. Why the NM1801xx Module Fits These Scenarios

The NM1801xx module was built around exactly this combination of requirements. It integrates:

- **Ambiq Apollo3 (Cortex-M4F)** — a low-power microcontroller with a hardware floating-point
  unit and DSP-oriented instruction extensions, capable of running real-time signal processing
  and a quantized neural network inference engine without external accelerators.
- **Semtech SX1262 LoRa radio** — a long-range, low-power radio transceiver providing the
  physical layer for both LoRaWAN wide-area networking and Northern Mechatronics' MeshConnect
  mesh stack.
- **MeshConnect (LRM)** — Northern Mechatronics' long-range mesh networking stack, which layers
  an IEEE 802.15.4-style MAC and full IPv6 addressing over the LoRa PHY, enabling multi-hop
  networks that extend coverage far beyond a single radio's range while keeping per-node power
  draw low.
- **Multi-RAT abstraction** — the application layer can select between BLE, LoRaWAN, and Mesh
  as its active radio access technology, letting the same firmware be deployed as a local mesh
  network, a wide-area LoRaWAN endpoint reporting to a gateway, or a BLE peripheral for mobile
  commissioning and diagnostics.

That combination — an MCU with enough headroom to run both DSP and machine learning inference,
and a radio subsystem that supports both wide-area and mesh topologies — is precisely what the
use cases in Section 1 demand: sense locally, decide locally, and get the result out over a link
built for range and battery life rather than bandwidth.

## 3. Why the Reference Application Is a Strong Fit

The NM1801xx reference application demonstrates fall detection (via IMU) and acoustic signature
detection (via DSP and TensorFlow) running side by side, broadcasting a notification whenever
either event is detected. The acoustic path is the focus of this paper. It works because the
Cortex-M4F is fast and capable enough to run a full spectrogram computation continuously in real
time, and TFLite Micro is compact and deterministic enough to run inference on that spectrogram
without a heap allocator, an operating system service, or a network connection back to a server.
Detection happens entirely on-device: a detection event is handed to the application's alert task,
which formats and transmits it simultaneously over the mesh network and any connected BLE client
— no cloud round-trip sits between an acoustic event and a notification reaching a listener.

## 4. How Acoustic Signature Recognition Works

The core idea behind acoustic signature recognition in this application is to treat sound the way
computer vision treats a picture. Raw audio by itself is a one-dimensional stream of amplitude
samples that is difficult for a small neural network to interpret directly. Converting that
stream into a spectrogram — a two-dimensional grid of frequency-band energy over time — turns the
problem into an image classification problem: does this "image" contain the pattern the model was
trained to recognize?

For the demo model included in this repository, that pattern is the sharp, broadband, high-energy
transient of a hand clap, used as a stand-in for an impulsive gunshot-like signature: a spike that
lights up many frequency bins at once for a very short duration, then decays quickly. A wildfire
acoustic-detection model, built on the identical pipeline, would instead be trained to recognize a
different acoustic texture — the sustained, broadband crackling and roar of combustion rather than
a single sharp transient. The point is that the underlying pipeline does not change: the same
spectrogram-generation and CNN-classification architecture recognizes either pattern, or any other
pattern a suitably trained model is given. Only the model itself — the trained weights — needs to
change.

```mermaid
flowchart LR
    A[PDM Microphone] --> B[DMA Double Buffer]
    B --> C[Windowed FFT / Spectrogram]
    C --> D{Frame Energy<br/>Above Threshold?}
    D -- No --> E[Discard Frame<br/>Skip Inference]
    D -- Yes --> F[Quantized Spectrogram<br/>Input Tensor]
    F --> G[TFLite Micro<br/>CNN Inference]
    G --> H{Match<br/>Detected?}
    H -- Yes --> I[Alert Task]
    I --> J[Mesh Multicast]
    I --> K[BLE Notify]
    H -- No --> E
```

## 5. Digital Signal Processing: Capturing and Analyzing Sound in Real Time

### From microphone to spectrogram

Audio enters the system through a PDM (pulse-density modulation) microphone. The PDM peripheral
streams its output into memory using DMA, filling one of two ping-pong buffers of 5,860 float32
samples each while the other buffer is processed — a classic double-buffering pattern that lets
capture and computation happen concurrently without dropped samples or blocking interrupts.

Each buffer is broken into overlapping analysis windows: a 256-sample window advanced in 128-sample
steps, giving 50% overlap between consecutive frames and roughly 44–45 time slices per buffer.
Each window is shaped with a Hamming function to reduce spectral leakage, then transformed with a
real FFT. The magnitude of each resulting complex spectrum is computed to produce 128 frequency
bins per time slice. Stacking these slices together produces a 128-bin-by-~44-timestep
spectrogram, which is then quantized to 8-bit values — turning a floating-point time-frequency
surface into a compact, fixed-point "image" ready for the classifier. All of this — the FFT, the
windowing, and the vector arithmetic used to build the spectrogram — runs using ARM's CMSIS-DSP
library, which is tuned to make full use of the Cortex-M4F's hardware floating-point unit.

### Energy-gated pre-filtering: the key to power efficiency

Running a windowed FFT continuously is comparatively cheap; running a full neural network
inference on every single frame, continuously, for months on a battery, is not. The reference
application's power efficiency comes from a simple but effective pre-filter: before every
spectrogram is handed to the TFLite Micro interpreter, the total frame energy — the sum of
magnitudes across the whole spectrum — is compared against a fixed threshold. Silence, background
hum, wind noise, and other low-energy frames never reach the classifier at all; the CNN inference
that occupies the 64 KB tensor arena is only invoked when a frame's energy indicates something
acoustically significant actually occurred. In an environment where the overwhelming majority of
captured audio is ambient noise, this pre-filter eliminates the majority of would-be inference
calls, which is precisely the kind of savings that separates a sensor with weeks of battery life
from one with years.

## 6. TensorFlow Lite for Microcontrollers: Machine Learning That Fits On-Chip

### The model fits comfortably within the module's memory

The acoustic classification model included in this reference application is a compact
convolutional network — 14.75 KB as a compiled-in TensorFlow Lite flatbuffer — run through a
`tflite::MicroInterpreter` configured with a fixed 64 KB tensor arena for all intermediate tensor
storage. Both the model and its working memory are allocated statically, with no heap allocation
at runtime, which keeps memory use bounded and deterministic — an important property for a device
that may run unattended for years. Even so, the combined footprint of model plus arena (roughly 80
KB) is a small fraction of what the NM1801xx family provides: the NM180100 variant offers 384 KB of
RAM and 980 KB of flash, and the NM180110 ("Plus") variant offers 768 KB of RAM and 2 MB of flash.
That headroom leaves substantial room to grow — larger models, additional sensing modalities, or
multiple models resident at once — well beyond what today's demo model requires.

### A small, fixed set of operations, accelerated in hardware

The interpreter is built with a `MicroMutableOpResolver` registering exactly five operations:
Quantize, Conv2D, MaxPool2D, Mean, and FullyConnected — enough to express the convolutional
classifier used here, with no unused operator code bloating the firmware. Convolution, pooling,
and fully-connected layers all run through CMSIS-NN, ARM's neural-network kernel library, which
provides hand-optimized implementations of these operations for the Cortex-M4F, taking advantage
of its FPU and quantized-integer arithmetic support.

### One architecture, more than one model

The five-operation resolver, the fixed tensor arena, and the flatbuffer-based model loading
(`tflite::GetModel()` simply parses whatever buffer it is pointed at) form an architecture that is
not tied to any single trained model. The demo model shipped in this repository — trained on
hand-clapping as a public-safety surrogate for gunshot detection — and Northern Mechatronics'
separately field-tested wildfire acoustic-detection model both fit within the same tensor arena
budget and the same five-operation set; they differ only in the trained weights contained in the
flatbuffer itself. That is a meaningful proof point: the same 64 KB of working memory and the same
inference pipeline have already been validated across two independent, real-world acoustic
recognition problems, not just a single demo.

This also points toward where the architecture can go next. Because model loading is just a
matter of handing a pointer to `GetModel()`, and the DSP pipeline itself is built around a
pluggable `dsp_algo_t` interface rather than hard-wired processing steps, the pieces are already
in place to load a different model from an external flash partition or an over-the-air update at
runtime, rather than requiring a full firmware rebuild for every new acoustic signature. That
capability is not implemented in the current reference application — today, the model is compiled
directly into the firmware image — but the static-allocation, pointer-based design is the natural
foundation for it, and is a direction the platform is well positioned to support.

## 7. MeshConnect and Multi-RAT Networking: Getting the Alert Out

Detecting an event on-device solves only half the problem in a remote deployment; the result still
has to reach someone. The application layer exposes three radio access technologies behind a
common interface — BLE, LoRaWAN, and Mesh — and can enable whichever is appropriate for a given
deployment, switching between LoRaWAN and Mesh as needed while BLE remains available
independently for local connections such as commissioning or diagnostics.

MeshConnect (LRM) is the long-range mesh option: it runs an IEEE 802.15.4-style MAC and full IPv6
addressing over the SX1262's LoRa physical layer, at 915 MHz with a 500 kHz bandwidth, spreading
factor 7, and 22 dBm transmit power. Nodes organize themselves into a hierarchy of roles — leader,
router, child, and detached — so that a detection made at the network's edge can hop through
intermediate router nodes to reach a leader or gateway, extending coverage well beyond what a
single radio link could reach on its own. For scenarios that call for a traditional wide-area
network back to a gateway rather than a peer-to-peer mesh, the same SX1262 radio also supports
LoRaWAN in the US915 band, using OTAA activation and Class A operation, with the radio powered
down between transmissions to conserve energy.

When the acoustic classifier detects a match, the alert task formats a detection report and
transmits it redundantly — as an IPv6 multicast over the mesh network and, if a client is
connected, as a BLE notification — repeating the transmission several times a few seconds apart to
guard against a single lost packet. This redundancy matters most in exactly the environments this
paper opened with: a forest, a rail platform, or a rangeland where a missed alert is not a minor
inconvenience but a missed detection of a real hazard.

```mermaid
flowchart TB
    A[Acoustic Match Detected] --> B[Alert Task]
    B --> C[Mesh: IPv6 Multicast<br/>Multi-hop via Router/Child Nodes]
    B --> D[BLE: GATT Notify<br/>If Client Connected]
    C --> E[Leader Node / Gateway]
    E --> F[Backhaul to Ranger Station<br/>or Monitoring System]
    D --> G[Nearby Mobile Client]
```

## 8. Dual-Use Potential

The reference application is deliberately dual-use. The signal-processing and inference pipeline
does not depend on whether the acoustic signature belongs to a public-safety event, a natural
hazard, or a defence-relevant object. A model can be trained and validated for the acoustic
patterns that matter to a particular deployment, then run locally on the same low-power NM1801xx
hardware.

### Civilian and public-safety applications

The hand-clap model included in this repository demonstrates a safe and repeatable development
proxy for gunshot-like impulsive sounds in places such as train stations, airports, stadiums, and
schools. The separately field-tested wildfire model demonstrates the other end of the operating
envelope: persistent, remote monitoring across forests and reserves where early detection can
give emergency services more time to respond. Similar models could support industrial fault
monitoring, infrastructure protection, or livestock and wildlife monitoring. In each case, the
device can make a first decision locally and transmit a compact event report instead of streaming
raw audio, reducing bandwidth, storage, and privacy exposure.

### Defence and border-monitoring applications

With appropriate training data, evaluation, and authorization, the same architecture can support
defence awareness and battlefield intelligence. Acoustic models could be developed to recognize
the characteristic signatures of drones, tracked vehicles such as tanks, or groups of dismounted
infantry. A distributed network along a border, protected installation, or remote access route
could then provide an early-warning layer when radar, optical sensors, or cellular infrastructure
are unavailable or too expensive to deploy continuously.

These examples should be understood as detection and classification aids rather than autonomous
engagement systems. A practical deployment would require representative field data, careful
calibration for weather and terrain, false-alarm analysis, human review, cybersecurity controls,
and compliance with applicable law, policy, and rules of engagement. The model output is a compact
indication that can cue a higher-level system or operator; it should not by itself determine a
response.

### Distributed RF observability

The mesh topology also changes the RF observation problem for an adversary. A network of sensors
spread across an area does not depend on one continuously transmitting hub: nodes can operate at
low duty cycle, and an event may be forwarded through different routers before reaching a leader
or gateway. This creates a spatially distributed, intermittent RF footprint — a broad transmission
"dome" rather than a single obvious emitter — which can make it more difficult to associate a
particular transmission with the physical location of an individual sensing node.

This is a complication, not a guarantee of concealment. Individual sensor localization is not guaranteed
to be difficult in every environment. LoRa transmissions can still be detected,
classified, and potentially geolocated by capable RF-monitoring systems, and network configuration,
traffic patterns, terrain, and node density all affect observability. A defence-oriented design
would therefore combine MeshConnect's distributed topology with disciplined transmission timing,
appropriate encryption and authentication, careful placement, and an explicit RF threat model.
The benefit is that compromising or locating one node does not necessarily reveal the location of
every sensor or eliminate the network's ability to route an alert.

```mermaid
flowchart LR
  A[Acoustic Event] --> B[Local Model Inference]
  B --> C{Application Profile}
  C --> D[Civilian Safety<br/>Wildfire / Public Venue]
  C --> E[Defensive Awareness<br/>Drone / Vehicle / Personnel]
  D --> F[Mesh Alert to<br/>Emergency Operator]
  E --> G[Mesh Alert to<br/>Authorized Monitoring System]
  F --> H[Distributed, Intermittent<br/>Multi-hop RF Footprint]
  G --> H
```

## 9. Conclusion

Wildfires do not wait for cellular coverage, and a threat in a crowded train station cannot wait
for a cloud service to respond. The NM1801xx reference application shows that a single,
battery-efficient module can listen continuously, recognize an acoustic signature entirely
on-device, and report it over a network built for range rather than bandwidth. The energy-gated
DSP pipeline keeps the expensive part of the computation — neural network inference — reserved
for the moments that actually matter, and the compact, statically-allocated TFLite Micro
architecture leaves enough memory headroom to support today's demo model, Northern Mechatronics'
field-tested wildfire detection model, and future signatures beyond either. Paired with
MeshConnect's long-range, low-power mesh networking and the flexibility to fall back to LoRaWAN or
BLE, the NM1801xx is built for exactly the class of problem where acoustic detection is needed
most: remote, unattended, and far from the infrastructure most connected devices take for granted.

---

### Appendix: Implementation References

- Spectrogram generation: [dsp/acoustic/algo_spectrogram.c](../dsp/acoustic/algo_spectrogram.c),
  [dsp/acoustic/acoustic.c](../dsp/acoustic/acoustic.c)
- PDM capture and DMA buffering: [dsp/acoustic/microphone.c](../dsp/acoustic/microphone.c)
- Pluggable DSP algorithm interface: [dsp/algo.h](../dsp/algo.h)
- DSP-to-AI interface and energy gating: [application/ai/application_dsp.c](../application/ai/application_dsp.c)
- TFLite Micro interpreter setup and inference: [application/ai/application_ai.cc](../application/ai/application_ai.cc)
- Compiled-in acoustic model: [application/ai/acoustic_model.cc](../application/ai/acoustic_model.cc)
- Alert generation and transmission: [application/alert_task.c](../application/alert_task.c)
- Multi-RAT abstraction: [application/comms/application_comms.c](../application/comms/application_comms.c)
- MeshConnect (LRM) mesh stack: [comms/lrm/lrm_task.c](../comms/lrm/lrm_task.c)
- LoRaWAN stack integration: [application/comms/lorawan/application_lorawan.c](../application/comms/lorawan/application_lorawan.c)
