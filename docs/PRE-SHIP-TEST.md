# Pre-shipment clock checks

Run on every assembled clock. Record unit ID, board revision, Arduino model,
clock firmware version, Wi-Fi module version (R4), calibration codes, date and tester.
These are functional acceptance checks, not regulatory certification.

## R4 WiFi firmware preparation

1. In Clock Setup's **Install / update firmware** tab, choose
   **Update R4 Wi-Fi firmware** (the app bundles Arduino's official updater). Use the release qualified for the production batch;
   **0.6.1 is the currently bench-tested version**. Qualify newer releases before
   substituting them. Updating our clock sketch alone does not update this module.
2. Disconnect all power and reconnect after the connectivity update. Do not upload
   the clock sketch while the board is still in ESP download mode.
3. Click **I have reconnected — restore clock firmware**: the connectivity updater overwrites
   the clock sketch. Check `STATUS` for the expected `firmware` and `wifi_firmware`.

Arduino's procedure:
https://support.arduino.cc/hc/en-us/articles/9670986058780-Update-the-connectivity-module-firmware-on-UNO-R4-WiFi

## Functional acceptance

1. Complete electrical bring-up and calibrate each fitted meter with the setup app.
   Verify zero, reference values, full sweep and return to live time. Save the codes.
2. Test both setting buttons. On R4, hold both for three seconds to resume NTP;
   confirm manual override clears.
3. On R4, configure the test Wi-Fi network and intended timezone. Fully power off
   and restart. Without setting time from the computer, require `source: "ntp"`,
   `time_valid: true`, `ntp_state: "synced"` and `ntp_checks: 7`. Check displayed time
   against a trusted clock and confirm saved calibration is unchanged. A Wi-Fi
   connection alone is not a passing time-sync test. Investigate any sync failure.
4. On R4, disconnect/search/reconnect Wi-Fi and confirm NTP sync resumes. Confirm
   the app can disconnect and reconnect USB, and the clock continues running.
5. For R3, omit Wi-Fi checks; set time over USB and verify buttons and calibration.
6. Remove factory Wi-Fi credentials with `WIFI_CLEAR`, confirm
   `wifi_configured: false`, and verify calibration remains saved. Do not ship with
   staff network credentials. Explain that R4 needs customer Wi-Fi setup after a
   power loss; without an RTC it cannot retain time while unpowered.

## R4 clock-hosted settings

1. With no saved network and Wi-Fi enabled, use USB to show the clock's access
   key. Join the setup network from a phone and open `http://192.168.4.1/`.
2. Save a timezone in the browser and verify it over USB. Start and cancel a
   calibration draft in the browser and confirm the previous scales are retained.
3. Submit a wrong network password. Verify the setup network comes back and the
   browser reports failure. Then use the correct password, note the address and
   continue on home Wi-Fi. Open that address on the home network, unlock with
   the access key, and check that the clock synchronizes over NTP.
4. Turn off Wi-Fi in the browser. Confirm the page and setup network are gone.
   Remove all power, restart, and verify Wi-Fi stays off and USB works. Turn it
   back on over USB and verify the clock rejoins the saved network.

### Pack a setup card for each clock

With USB connected, choose **Wi-Fi → Show access key** in Clock Setup or send
`WIFI_PAIR` over USB. Copy these three items onto a card or label packed with
that clock. Keep the device's password out of shared test logs.

| Card field | What to print |
| --- | --- |
| Setup Wi-Fi name (SSID) | The exact `setup_ssid` for this clock |
| Wi-Fi password / browser access key | The exact `setup_key` for this clock. It serves both purposes |
| Setup URL | `http://192.168.4.1/` |

The customer can power on the clock, join its Wi-Fi using the card, and open the
URL in a browser. After acceptance, use `WIFI_CLEAR` to remove the test network.
Leave Wi-Fi on, power-cycle the clock, and verify a phone can reach the setup
page using the packed card. For USB recovery, **Show access key** displays the
same details for that unit.

## Observed NTP issue

The bench R4 initially reported connectivity firmware 0.2.1 and failed at UDP
`endPacket()`. After updating to 0.6.1, retrying and restoring the clock sketch,
real NTP replies passed all validation checks. An initial send also failed after
that update, so the old module version is not established as the sole cause.
Clock firmware now retries failed packet sends after five seconds and reports
which send stage failed. Successful sync retains the hourly refresh interval.
