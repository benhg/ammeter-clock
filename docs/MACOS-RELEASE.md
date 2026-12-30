# macOS distribution checklist

Target: downloadable, self-contained `Ammeter Clock.app` in a ZIP
on GitHub Releases. Customers extract it and drag it into Applications;
they do not install Python, enter shell commands, or bypass Gatekeeper.
The app is not a Mac App Store application. No Installer certificate is
required for the ZIP format.

## 1. Verify Apple signing access on a normal Mac login session

- [ ] Apple Developer Program membership is active.
- [ ] In Keychain Access → My Certificates, the **Developer ID Application**
  certificate expands to its corresponding private key. Verify with
  `security find-identity -v -p codesigning`. A downloaded `.cer` alone
  is not a signing identity. Do not revoke or replace a working identity.
- [ ] The `clock-notary` Keychain profile works:
  `xcrun notarytool history --keychain-profile clock-notary`.
  If it does not, use `xcrun notarytool store-credentials clock-notary`
  and enter the Apple ID, Team ID, and app-specific password at the
  protected prompts. Never paste signing credentials, a private key, or
  an app-specific password into chat or source control.

## 2. Qualify a customer ZIP locally

Build on a clean checkout of the intended release commit. Run the tests
and build on the target architecture. The two architectures require
separate builds (Apple Silicon and Intel); do not relabel either as universal.

```sh
python -m pip install -r tools/clock_setup/requirements.txt pyinstaller==6.22.0
QT_QPA_PLATFORM=offscreen python -m unittest discover -s tests -p 'test_*.py'
export MACOS_SIGNING_IDENTITY='Developer ID Application: Your Name (TEAMID)'
export MACOS_NOTARY_PROFILE=clock-notary
python tools/clock_setup/build_app.py --macos-release
python tools/clock_setup/smoke_app.py
cat dist-clock/build-result.json
```

- [ ] The signing identity is verified, Apple's notarization says Accepted,
  the bundle has a validated ticket, and Gatekeeper accepts it.
- [ ] The manifest says `notarized`, and the smoke test extracts the ZIP,
  validates signatures and ticket, and launches with bundled tools.
- [ ] On another Mac or clean user account, download the archived ZIP and
  double-click the extracted app. Verify no Python install or security
  bypass is necessary. Connect an Arduino, set time, disconnect, and
  exercise the calibration and flashing error recovery paths.
- [ ] Record the exact source commit and SHA-256 for each qualified ZIP.
  Do not attach a new build to an older release with different source.

If notarization is delayed, preserve the exact app and its sibling
`notarization.json`; the build manifest identifies both. Resume using
`build_app.py --macos-release --resume-app "/path/to/Ammeter Clock.app" --resume-id UUID`.
If Apple rejects the submission, use `xcrun notarytool log UUID --keychain-profile clock-notary`
and fix the reported issue before resubmitting. Never upload an archive
whose successful manifest is absent or whose Git commit does not match the tag.

## 3. Automate future releases (recommended)

For both Mac architectures, configure GitHub Actions repository secrets
with the existing Developer ID Application identity and its private key
exported to a password-protected PKCS#12 file. Use a dedicated app-specific
password for notarization. The repository owner must authorize storing
the signing identity in GitHub; keep the private key in the login Keychain
if local-only releases are preferred.

Required secret names:

| Secret | Value |
|---|---|
| APPLE_CERTIFICATE_P12_BASE64 | Base64 of password-protected PKCS#12 |
| APPLE_CERTIFICATE_PASSWORD | Export password |
| APPLE_ID | Apple Developer account |
| APPLE_TEAM_ID | Developer team ID |
| APPLE_APP_SPECIFIC_PASSWORD | Dedicated notarization password |
| MACOS_SIGNING_IDENTITY | Exact Developer ID Application identity |

Use the GitHub encrypted secret entry UI or authenticated GitHub CLI with
secure input. Do not enable shell tracing or commit credential files.
Remove temporary export files when done and keep a secure backup of the
signing key. The CI helper imports the identity into an ephemeral runner
Keychain and explicitly uses that Keychain for notarization.

- [ ] Run **Desktop apps** manually with **sign_macos** enabled for the
  intended commit. Confirm notarized ZIPs appear for arm64 and x64, and
  all tests pass. Manual runs do not publish a release.
- [ ] Once qualified, tag the intended source commit with the next release
  version. The tagged run signs/notarizes, smoke-tests, and publishes the
  archives plus checksums to GitHub Releases. Unsigned development bundles
  remain Actions artifacts only.
- [ ] Verify both release assets download, extract, and launch as expected;
  check SHA256SUMS.txt.

Apple references:
- [Notarize macOS software](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)
- [Developer ID certificates](https://developer.apple.com/help/account/certificates/create-developer-id-certificates)
