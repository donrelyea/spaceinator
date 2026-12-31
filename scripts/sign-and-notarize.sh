#!/usr/bin/env bash
# Sign and notarize Spaceinator macOS artefacts.
# Required secrets (GitHub Actions):
#   MACOS_CERT_P12_BASE64, MACOS_CERT_PASSWORD,
#   APPLE_API_KEY_P8_BASE64, APPLE_API_KEY_ID, APPLE_API_ISSUER_ID, APPLE_TEAM_ID
# If secrets are missing, ad-hoc sign and continue so CI can still upload builds.
# Secret values are never printed.

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ARTEFACTS="${1:-$ROOT/build/Spaceinator_artefacts/Release}"
VST3="$ARTEFACTS/VST3/Spaceinator.vst3"
AU="$ARTEFACTS/AU/Spaceinator.component"
APP="$ARTEFACTS/Standalone/Spaceinator.app"

have_secrets=1
for v in MACOS_CERT_P12_BASE64 MACOS_CERT_PASSWORD APPLE_API_KEY_P8_BASE64 APPLE_API_KEY_ID APPLE_API_ISSUER_ID APPLE_TEAM_ID; do
  if [[ -z "${!v:-}" ]]; then
    have_secrets=0
  fi
done

sign_adhoc() {
  echo "NOTICE: macOS signing secrets are not configured on this repository."
  echo "NOTICE: Continuing with ad-hoc signing so CI can still build, test, run pluginval, and upload artefacts."
  for bundle in "$VST3" "$AU" "$APP"; do
    if [[ -e "$bundle" ]]; then
      codesign --force --deep --sign - "$bundle" || true
    fi
  done
}

if [[ "$have_secrets" -eq 0 ]]; then
  sign_adhoc
  exit 0
fi

echo "All six signing secrets are present. Starting Developer ID signing and notarization."

WORKDIR="$(mktemp -d)"
cleanup() { rm -rf "$WORKDIR"; }
trap cleanup EXIT

KEYCHAIN="$WORKDIR/spaceinator-signing.keychain-db"
KEYCHAIN_PASSWORD="$(openssl rand -base64 24)"
CERT_P12="$WORKDIR/cert.p12"
API_KEY="$WORKDIR/AuthKey.p8"

# Decode secrets to files. Never echo the secret values.
printf '%s' "$MACOS_CERT_P12_BASE64" | base64 --decode > "$CERT_P12"
printf '%s' "$APPLE_API_KEY_P8_BASE64" | base64 --decode > "$API_KEY"
chmod 600 "$CERT_P12" "$API_KEY"

security create-keychain -p "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security set-keychain-settings -lut 21600 "$KEYCHAIN"
security unlock-keychain -p "$KEYCHAIN_PASSWORD" "$KEYCHAIN"
security import "$CERT_P12" -k "$KEYCHAIN" -P "$MACOS_CERT_PASSWORD" -T /usr/bin/codesign -T /usr/bin/security
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$KEYCHAIN_PASSWORD" "$KEYCHAIN" >/dev/null
security list-keychains -d user -s "$KEYCHAIN" login.keychain

IDENTITY="$(security find-identity -v -p codesigning "$KEYCHAIN" | sed -n 's/.*"\(Developer ID Application:[^"]*\)"/\1/p' | head -n 1)"
if [[ -z "$IDENTITY" ]]; then
  echo "ERROR: No Developer ID Application identity found after importing the certificate."
  exit 1
fi

echo "Signing with Developer ID Application identity."

sign_bundle() {
  local bundle="$1"
  if [[ ! -e "$bundle" ]]; then
    echo "ERROR: Missing bundle: $bundle"
    exit 1
  fi
  # Sign nested Mach-O files first, then the bundle, with hardened runtime.
  while IFS= read -r -d '' bin; do
    codesign --force --options runtime --timestamp --sign "$IDENTITY" "$bin"
  done < <(find "$bundle" -type f \( -perm -111 -o -name '*.dylib' \) -print0)
  codesign --force --deep --options runtime --timestamp --sign "$IDENTITY" "$bundle"
  codesign --verify --verbose=2 "$bundle"
  if ! codesign -dv --verbose=4 "$bundle" 2>&1 | grep -q "Authority=Developer ID Application"; then
    echo "ERROR: $bundle is not signed with a Developer ID Application certificate."
    exit 1
  fi
  echo "Developer ID signed: $bundle"
}

sign_bundle "$VST3"
sign_bundle "$AU"
sign_bundle "$APP"

STAGE="$WORKDIR/stage"
mkdir -p "$STAGE"
ditto "$VST3" "$STAGE/Spaceinator.vst3"
ditto "$AU" "$STAGE/Spaceinator.component"
ditto "$APP" "$STAGE/Spaceinator.app"
NOTARY_ZIP="$WORKDIR/Spaceinator-notarize.zip"
ditto -c -k --keepParent "$STAGE" "$NOTARY_ZIP"

echo "Submitting notarization request to Apple."
NOTARY_OUT="$WORKDIR/notary-result.txt"
xcrun notarytool submit "$NOTARY_ZIP" \
  --key "$API_KEY" \
  --key-id "$APPLE_API_KEY_ID" \
  --issuer "$APPLE_API_ISSUER_ID" \
  --team-id "$APPLE_TEAM_ID" \
  --wait \
  --output-format plist > "$NOTARY_OUT"

STATUS="$(/usr/libexec/PlistBuddy -c 'Print :status' "$NOTARY_OUT" 2>/dev/null || true)"
if [[ "$STATUS" != "Accepted" ]]; then
  echo "ERROR: Notarization status was '${STATUS:-unknown}', expected Accepted."
  # Print only the status and id fields, never credentials.
  /usr/libexec/PlistBuddy -c 'Print :id' "$NOTARY_OUT" 2>/dev/null || true
  /usr/libexec/PlistBuddy -c 'Print :message' "$NOTARY_OUT" 2>/dev/null || true
  exit 1
fi
echo "Notarization accepted."

for bundle in "$VST3" "$AU" "$APP"; do
  xcrun stapler staple "$bundle"
  xcrun stapler validate "$bundle"
  echo "Stapled and validated: $bundle"
done

echo "Signing, notarization, and stapling complete."
