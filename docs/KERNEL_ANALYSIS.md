# Vocal Rider kernel analysis

The installed reference inspected for this task is Waves Vocal Rider 16.7.33.189,
including its ARM64 `GenericMacArm.dylib` kernel. This document records analyst
findings and equations. No reference binary, disassembly, graphics or proprietary
source code is included in the repository.

Static observations came from the installed kernel and symbol-bearing wrapper.
Private REA evidence for the kernel capture is retained outside version control
in `.deps/rea-kernel-private.json` (capture `ev_ded69e4bd19d53a8b74cc95fbb8100e342b8c4acef1b8fd46c47ae9d2ae600f9`). These observations do not
establish a complete reconstruction of the Waves wrapper or host integration.

## Observed signal structure

The output multiplies the original audio by one linked gain. Detector filtering
does not filter the audible signal. Stereo vocal and music detector inputs use
the arithmetic mean of their channels; opposite polarity therefore cancels in
the detector. This matches the reference and differs from a maximum-channel
stereo detector.

Both detectors pass through a low shelf at 100 Hz with total gain −18 dB and a
high shelf at 6500 Hz with total gain −6 dB. Each second-order shelf is formed by
squaring a first-order transfer designed with half the total shelf gain. The
reference retains float histories and coefficients, uses double intermediates,
and carries quantization residuals through the filter and one-pole calculations.

For a first-order shelf, let `A = 10^(halfGainDb / 20)`, `z = (A−1)/(A+1)` and
`theta = 2*pi*frequency/sampleRate`, capped just below pi. For the low shelf,
`alpha = −z` and `h = (A−1)/2`; for the high shelf, `alpha = z` and
`h = (1−A)/2`. With `m = (A+1)/2`:

```
a = (alpha − cos(theta)) /
    (1 − alpha*cos(theta) + sqrt(1−alpha²)*sin(theta))
b0 = m + a*h
b1 = h + a*m
H(z) = (b0 + b1*z^-1) / (1 + a*z^-1)
```

Squaring that transfer gives the detector biquad. The kernel's coefficient
storage halves the coefficients and doubles the recurrence; VoxSurfer uses the
equivalent full coefficients with the same float quantization.

## Detector and gain equations

`k(ms) = pow(0.367879441, 1/(sampleRate*ms*0.001))`.

The vocal detector contains a fast smoothed power estimate `E` with 0.01 ms
attack and release, plus a separate multiplicative envelope `B`. Music has its
own multiplicative envelope `M`. Both envelopes start at `10^(−42/10)`.

The active test is `E > spillPower + 10^((−14−vocalSensitivity)/10)*B`.
The spill contribution is zero at the minimum setting. The visual activity
indicator has an additional short decay; parking uses the active test itself.

When instantaneous vocal power plus the bias exceeds `B`, it multiplies `B` by
`(2−k(attack))²`. Otherwise `B` decays by `k(release)²` while active, and by
`k(hold)²` while inactive. Vocal attack is 50 ms in Slow and 10 ms in Fast;
release is 1009 ms and hold is 5000 ms. Music uses the same rising rule with
105 ms attack, then 2013 ms release while instantaneous power exceeds `M/8`,
and 5000 ms hold below that threshold.

The automatic gain stores a shifted linear value `G`. Let
`offset = 0.5*10^(minimum/20)`. Internal limits are `offset` and
`10^(maximum/20) − offset`; the actual audio gain is `(G + offset)*outputTrim`.
For active vocals, each sample updates:

```
ratio = (10^(target/10) + musicWeight*M) / (B*G²)
ratio = clamp(ratio, k(rideAttack), 1/k(1000))
G = clamp(G*ratio, internalMinimum, internalMaximum)
```

The ride attack is 0.55 ms in Slow and 0.35 ms in Fast. Music weight is
`0.1*10^(musicSensitivity/10)` when a music sidechain is connected; the −12.1 dB
sentinel turns it off. This is an additive power reference, not an adaptive
baseline offset in dB.

Inactive vocals hold the current gain for 500 ms in Slow or 50 ms in Fast,
then park toward the chosen idle gain using multiplicative ratio limits from
1205 ms attack/release. Output trim uses a separate linear gain smoother with
10 ms reduction and 50 ms increase.

## Runtime validation and remaining differences

Run the optional local reference comparison with:

```
arch -arm64 /usr/bin/python3 scripts/reference-kernel-probe.py
```

The script loads the user's installed ARM64 kernel and supplies independently
constructed coefficients and initial states for eight three-second scenarios.
The same input sample arrays feed the native kernel and the C++ engine. The
C++ engine processes blocks of 127 samples, while the reference receives each
complete scenario in one call. Mono and stereo kernel entry points are exercised,
including the reference's explicit sidechain channel descriptor.

| Scenario | Compared output samples | Maximum absolute error | RMS error |
| --- | ---: | ---: | ---: |
| Default mono, 48 kHz | 144,000 | 9.68575478e-7 | 1.40959029e-7 |
| Fast mono, 48 kHz | 144,000 | 2.98023224e-7 | 2.55311450e-8 |
| Active stereo, 48 kHz | 288,000 | 7.59959221e-7 | 5.72003238e-8 |
| Mono with music sidechain, sensitivity +6 dB | 144,000 | 5.81145287e-7 | 1.19212614e-7 |
| Stereo with stereo music sidechain, +6 dB | 288,000 | 8.94069672e-7 | 9.10289570e-8 |
| Output trim −3 dB | 144,000 | 6.85453415e-7 | 9.97915153e-8 |
| Asymmetric ride range −3/+9 dB | 144,000 | 9.53674316e-7 | 1.40972224e-7 |
| Fast stereo with sidechain, 96 kHz, output +2 dB | 576,000 | 4.17232513e-7 | 7.49288965e-8 |

All 1,872,000 compared output samples passed the probe's absolute error bound of
`1e-5`. Signals contain level steps and a final silent vocal section; music
sidechains also change level during the scenarios.

These are bounded native-kernel comparisons with supplied coefficients. They do
not establish complete waveform equivalence for all settings, the full Waves
wrapper, automation timing, presets, or every sample rate. Manual/Read override
and invalid-sample protection are independently implemented behavior; the
optional native probe does not currently exercise them. Host Write remains a
50 Hz real-time stream and is not available during offline rendering.

Behavior tests additionally cover silence, boost/cut limits, stereo channel
ratios and cancellation, finite bypass bit transparency, manual/Read control,
parking, sidechain influence, response speeds, block-size independence,
44.1/48/96/192 kHz, and recovery from NaN/Inf input.
