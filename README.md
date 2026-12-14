# GAMA 350 (Stoen Operator) P1 reader for Home Assistant

ESPHome firmware that reads an Elgama **GAMA 350** electricity meter from
**Stoen Operator** (Warsaw, Poland) through its P1 port, using a Universal P1
Port Dongle (ESP32-S3). Readings arrive in Home Assistant every second, and
every telegram's checksum is verified.

This repository covers this one meter. For the dongle itself:

- **Buy:** [Universal P1 Port Dongle at TinyTronics](https://www.tinytronics.nl/en/home-automation/sensors/energy/universal-p1-port-dongle-for-smart-meter-esp32-s3)
- **Schematic and examples for other meters:**
  [Leotro-Engineering/Universal-P1-Port-Dongle](https://github.com/Leotro-Engineering/Universal-P1-Port-Dongle)

## Does it fit my meter?

It is for a GAMA 350 that sends **plain text** on P1 and identifies itself as
`/EGM5SM310`. No keys (EK or AK) are needed.

Stoen's documentation says P1 data is encrypted, and other owners report
encrypted GAMA 350 meters. Those are not supported here. Trying this firmware on
one gives no readings, but cannot harm or lock the meter.

## Setup

1. **Activate the port.** Ask Stoen Operator to enable the HAN/P1 interface. It
   is free and can take up to 2 months. If the terminal cover has no opening
   for the P1 socket, Stoen replaces it; do not remove the cover yourself.
2. **Add your secrets.** Copy `secrets.example.yaml` to `secrets.yaml` and fill
   it in.
3. **Flash over USB the first time.** Connect the dongle to the computer and run
   this, choosing the USB port when asked. If the dongle is not found, hold
   **BOOT** while plugging it in.

   ```bash
   uvx esphome run gama350.yaml
   ```

4. **Plug it into the meter.** Use an RJ12 cable from the meter to **P1 IN**.
   The meter powers the dongle.
5. **Add it to Home Assistant.** It appears under *Settings → Devices &
   services*. Enter your `api_encryption_key` when asked.
6. **Energy dashboard.** Use *Energy Import Total* for grid consumption and
   *Energy Export Total* for return to grid.

Later updates go over Wi-Fi with the same command. With the ESPHome add-on for
Home Assistant, copy `gama350.yaml` and the `components` folder together.

## What this meter sends

| Property | Value |
|---|---|
| Serial settings | 115200 baud, 8N1; the dongle inverts the line in hardware |
| Interval | One telegram per second while Data Request is high |
| Length | 522 bytes |
| Identification | `/EGM5SM310` |
| Checksum | CRC-16/X-25 (see below) |

An example with made-up values, shortened:

```text
/EGM5SM310

0-0:1.0.0(260101120000W)
1-0:1.8.0(001234.567*kWh)     import, total
1-0:1.8.1(001234.567*kWh)     import, tariffs 1-4 (1.8.1 to 1.8.4)
1-0:2.8.0(000000.000*kWh)     export, total
1-0:2.8.1(000000.000*kWh)     export, tariffs 1-4 (2.8.1 to 2.8.4)
1-0:1.7.0(00.500*kW)          import, power now
1-0:2.7.0(00.000*kW)          export, power now
0-0:96.1.0(...)               equipment ID
!XXXX
```

There is no voltage or current, and no power per phase.

The time is `YYMMDDhhmmss` plus `W` (winter, UTC+1) or `S` (summer, UTC+2). The
firmware converts it to a normal timestamp and updates *Meter Timestamp* once a
minute. All other sensors update every second.

## What was done

**1. Started by expecting encryption.** Stoen's documentation says the data is
encrypted, so the first attempt tried to decrypt it. A telegram arrived every
second, but each one was rejected:

```text
Decryptor: unknown start byte 0x30.
```

**2. Found that the data is plain text.** Byte `0x30` is the character `0`, the
start of an ordinary `0-0:1.0.0(...)` line. Logging the raw data confirmed it.
No decryption is needed.

**3. Switched to ESPHome's own `dsmr` component.** It reads these telegrams
without third-party code, but only with its checksum check turned off.

**4. Identified the checksum.** The meter does not use the standard DSMR
checksum. Trying common CRC-16 variants on 76 captured telegrams gave one that
matched all of them:

| Property | This meter | Standard DSMR |
|---|---|---|
| Algorithm | CRC-16/X-25 | CRC-16/ARC |
| Polynomial | `0x1021` | `0x8005` |
| Initial value, final XOR | `0xFFFF`, `0xFFFF` | `0x0000`, `0x0000` |
| Byte order in the text | Low byte first | High byte first |
| Covers | `/` to `!`, inclusive | `/` to `!`, inclusive |

**5. Added a checksum component.**
[`components/p1_crc_x25`](components/p1_crc_x25) sits between the UART and
`dsmr`. It drops damaged telegrams and passes good ones on with a standard DSMR
checksum, so `dsmr` runs unmodified with `crc_check: true`.

**Result.** In the first 2½ minutes on the meter, all nine sensors updated every
second and no telegram was rejected.

## Is it safe for the meter?

Nothing found in the configuration or the dongle's schematic could harm it:

- Stoen describes P1 as one-way: the meter cannot be controlled through it.
- The firmware has no transmit pin, and the checksum component discards writes.

We found no published current limit for this meter's P1 port. If the dongle
reboots or drops off Wi-Fi, power it over USB as well, or lower `output_power`
under `wifi:`.

## Reading the log

```bash
uvx esphome logs gama350.yaml
```

| Message | Meaning |
|---|---|
| `Checksums since start: … correct, … rejected` | Normal, about once a minute |
| `Telegram rejected: wrong checksum` | Damaged telegram. Now and then is fine; if frequent, check the cable |
| Only rejected telegrams, or no readings | The format may have changed, for example if Stoen turned encryption on |
| No telegrams at all | The port is not active yet, or the cable is in P1 OUT |
| Cannot connect to the dongle | Check that the computer is on the same network and not on a VPN |

Raw telegrams contain the meter's equipment ID. Remove it before sharing logs.

## Tests

The checksum code is plain C++ and can be tested without the dongle:

```bash
tests/run.sh
```

A 16-bit checksum is not perfect: about 1 in 65,000 badly damaged telegrams
passes by chance. Every single wrong digit is caught.

## Versions

Built and tested with ESPHome 2026.11.3. The checksum component depends on
ESPHome's internal UART interface, so a later version may need a small change.

## References

- [Stoen Operator: Interfejs sieci HAN (PDF, Polish)](https://www.stoen.pl/files/2024-11/interfejs-sieci-han-w-stoen-operator-v1-0.pdf)
- [ESPHome `dsmr` component](https://esphome.io/components/sensor/dsmr/)
- [ArturHome forum: Elgama Gama-350 i port P1](https://forum.arturhome.pl/t/elgama-gama-350-i-port-p1/13722)
  (Polish)
