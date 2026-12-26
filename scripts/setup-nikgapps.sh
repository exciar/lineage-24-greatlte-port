#!/usr/bin/env bash
# setup-nikgapps.sh [path-to-nikgapps-zip]
# Populates ~/l24/src/vendor/nikgapps from NikGapps Core 17 (ARM64, no EROFS APEX)
# plus the Google app (Velvet) from the GoogleSearch addon for native Circle to Search.
set -euo pipefail

ZIP_NAME="NikGapps-core-arm64-17-20261119-signed.zip"
ZIP_SHA256="bad7cc1627bc10388023bc61b016e6dc49cc68057e525aa93997b2681a4624ba"
ZIP_URL="https://sourceforge.net/projects/nikgapps/files/Releases/Android-17/19-Nov-2026/${ZIP_NAME}/download"

SRC="${HOME}/l24/src"
OUT="${SRC}/vendor/nikgapps"
ZIP_PATH="${1:-${HOME}/l24/downloads/${ZIP_NAME}}"

# Google app (Velvet) for native Circle to Search: Launcher3 quickstep calls
# ContextualSearchManager on nav-handle / home-button long-press, which launches
# Velvet's android.app.contextualsearch.action.LAUNCH_CONTEXTUAL_SEARCH activity.
SEARCH_ZIP_NAME="NikGapps-Addon-17-GoogleSearch-20261119-signed.zip"
SEARCH_ZIP_SHA256="dbaaf593768e00f30c50952039de0c45854c6df7fd0d0f9dda0838761d5f75e2"
SEARCH_ZIP_URL="https://sourceforge.net/projects/nikgapps/files/Releases/Android-17/19-Nov-2026/Addons/${SEARCH_ZIP_NAME}/download"
SEARCH_ZIP_PATH="${HOME}/l24/downloads/${SEARCH_ZIP_NAME}"

if [ ! -f "$ZIP_PATH" ]; then
  mkdir -p "$(dirname "$ZIP_PATH")"
  echo "Downloading ${ZIP_NAME}..."
  curl -sSL -A "curl/8.5" -o "$ZIP_PATH" "$ZIP_URL"
fi

echo "${ZIP_SHA256}  ${ZIP_PATH}" | sha256sum -c -

if [ ! -f "$SEARCH_ZIP_PATH" ]; then
  echo "Downloading ${SEARCH_ZIP_NAME}..."
  curl -sSL -A "curl/8.5" -o "$SEARCH_ZIP_PATH" "$SEARCH_ZIP_URL"
fi
echo "${SEARCH_ZIP_SHA256}  ${SEARCH_ZIP_PATH}" | sha256sum -c -

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
unzip -q "$ZIP_PATH" -d "$TMP/outer"
for z in "$TMP"/outer/AppSet/Core/*.zip; do
  b="$(basename "$z" .zip)"
  mkdir -p "$TMP/inner/$b"
  unzip -q "$z" -d "$TMP/inner/$b"
done
unzip -q "$SEARCH_ZIP_PATH" "AppSet/GoogleSearch/Velvet.zip" -d "$TMP/search"
mkdir -p "$TMP/inner/Velvet"
unzip -q "$TMP/search/AppSet/GoogleSearch/Velvet.zip" -d "$TMP/inner/Velvet"

# Fail loudly if any APEX ever slips into the package
if find "$TMP/inner" -iname '*.apex' | grep -q .; then
  echo "ERROR: APEX file found inside NikGapps zip" >&2
  exit 1
fi

rm -rf "$OUT"
mkdir -p \
  "$OUT/proprietary/product/priv-app/PrebuiltGmsCoreVic" \
  "$OUT/proprietary/product/priv-app/Phonesky" \
  "$OUT/proprietary/product/priv-app/Velvet" \
  "$OUT/proprietary/product/app/GoogleContactsSyncAdapter" \
  "$OUT/proprietary/product/app/GoogleCalendarSyncAdapter" \
  "$OUT/proprietary/product/framework" \
  "$OUT/proprietary/product/lib" \
  "$OUT/proprietary/product/lib64" \
  "$OUT/proprietary/product/etc/default-permissions" \
  "$OUT/proprietary/product/etc/permissions" \
  "$OUT/proprietary/product/etc/security/fsverity" \
  "$OUT/proprietary/product/etc/sysconfig" \
  "$OUT/proprietary/product/etc/init" \
  "$OUT/proprietary/system_ext/priv-app/GoogleServicesFramework" \
  "$OUT/proprietary/system_ext/etc/permissions" \
  "$OUT/overlay/GmsCoreOverlay/res/values"

I="$TMP/inner"
cp "$I/GmsCore/___priv-app___PrebuiltGmsCoreVic/PrebuiltGmsCoreVic.apk" \
   "$OUT/proprietary/product/priv-app/PrebuiltGmsCoreVic/"
cp "$I/GooglePlayStore/___priv-app___Phonesky/Phonesky.apk" \
   "$OUT/proprietary/product/priv-app/Phonesky/"
cp "$I/Velvet/___priv-app___Velvet/Velvet.apk" \
   "$OUT/proprietary/product/priv-app/Velvet/"
cp "$I/GoogleServicesFramework/___priv-app___GoogleServicesFramework/GoogleServicesFramework.apk" \
   "$OUT/proprietary/system_ext/priv-app/GoogleServicesFramework/"
cp "$I/GoogleContactsSyncAdapter/___app___GoogleContactsSyncAdapter/GoogleContactsSyncAdapter.apk" \
   "$OUT/proprietary/product/app/GoogleContactsSyncAdapter/"
cp "$I/GoogleCalendarSyncAdapter/___app___GoogleCalendarSyncAdapter/GoogleCalendarSyncAdapter.apk" \
   "$OUT/proprietary/product/app/GoogleCalendarSyncAdapter/"

cp "$I/GmsCore/___framework/"*.jar "$OUT/proprietary/product/framework/"
cp "$I/GmsCore/___lib/libjni_latinimegoogle.so" "$OUT/proprietary/product/lib/"
cp "$I/GmsCore/___lib64/libjni_latinimegoogle.so" "$OUT/proprietary/product/lib64/"
cp "$I/GmsCore/___lib64/libgdx.so" "$OUT/proprietary/product/lib64/"

cp "$I/GmsCore/___etc___default-permissions/default-permissions-nikgapps.xml" \
   "$OUT/proprietary/product/etc/default-permissions/"

# Product permissions
for f in \
  "$I/GmsCore/___etc___permissions/NikGapps-privapp-permissions-google-p.xml" \
  "$I/GmsCore/___etc___permissions/NikGapps-privapp-permissions-google.xml" \
  "$I/GmsCore/___etc___permissions/NikGapps-split-permissions-google.xml" \
  "$I/GmsCore/___etc___permissions/com.google.android.gms.xml" \
  "$I/GooglePlayStore/___etc___permissions/com.android.vending.xml" \
  "$I/Velvet/___etc___permissions/com.google.android.googlequicksearchbox.xml"; do
  cp "$f" "$OUT/proprietary/product/etc/permissions/"
done

# system_ext permissions
for f in \
  "$I/GmsCore/___etc___permissions/NikGapps-privapp-permissions-google-se.xml" \
  "$I/GoogleServicesFramework/___etc___permissions/com.google.android.gsf.xml"; do
  cp "$f" "$OUT/proprietary/system_ext/etc/permissions/"
done

# fsverity certs
cp "$I/GmsCore/___etc___security___fsverity/"*.der \
   "$OUT/proprietary/product/etc/security/fsverity/"

# Core sysconfig XMLs only (skip Pixel-specific hardware/feature declarations)
for f in \
  google.xml \
  google_build.xml \
  d2d_cable_migration_feature.xml \
  NikGapps-google-hiddenapi-package-whitelist.xml \
  NikGapps-google-install-constraints-package-allowlist.xml \
  NikGapps-google-staged-installer-whitelist.xml \
  contextual_search.xml; do
  cp "$I/GmsCore/___etc___sysconfig/$f" "$OUT/proprietary/product/etc/sysconfig/"
done

cat > "$OUT/proprietary/product/etc/permissions/com.google.android.dialer.support.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<permissions>
    <library name="com.google.android.dialer.support"
             file="/system/product/framework/com.google.android.dialer.support.jar" />
    <feature name="com.google.android.apps.dialer.SUPPORTED" />
    <feature name="com.google.android.apps.dialer.call_recording_audio" />
</permissions>
XML

cat > "$OUT/proprietary/product/etc/permissions/com.google.android.maps.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<permissions>
    <library name="com.google.android.maps"
             file="/system/product/framework/com.google.android.maps.jar" />
</permissions>
XML

cat > "$OUT/proprietary/product/etc/init/nikgapps.rc" <<'RC'
on init
    setprop ro.com.google.gmsversion 17_202611
RC

# Convert GmsCoreOverlay.apk resources into a source RRO so Soong signs & installs it cleanly
AAPT2="$(ls "$SRC/prebuilts/sdk/tools/linux/bin/aapt2" "$SRC/out/host/linux-x86/bin/aapt2" 2>/dev/null | head -n 1)"
"$AAPT2" dump resources "$I/GmsCore/___overlay/GmsCoreOverlay.apk" > "$TMP/overlay.txt"
# VelvetOverlay: config_defaultAssistant + config_defaultContextualSearch{Enabled,Key,LegacyEnabled}
"$AAPT2" dump resources "$I/Velvet/___overlay/VelvetOverlay.apk" >> "$TMP/overlay.txt"
python3 - "$TMP/overlay.txt" "$OUT/overlay/GmsCoreOverlay/res/values/config.xml" <<'PY'
import re, sys, xml.sax.saxutils as sx

src_path, dst_path = sys.argv[1], sys.argv[2]
text = open(src_path, encoding="utf-8").read().splitlines()
seen = set()

lines = ['<?xml version="1.0" encoding="utf-8"?>', '<resources>']
i = 0
while i < len(text):
    m = re.match(r'\s*resource\s+0x[0-9a-f]+\s+(\w+)/(\S+)', text[i])
    if not m:
        i += 1
        continue
    rtype, rname = m.group(1), m.group(2)
    i += 1
    body = []
    while i < len(text) and not re.match(r'\s*resource\s+0x', text[i]) and not re.match(r'\s*type\s+\w+', text[i]):
        body.append(text[i])
        i += 1
    if rname in seen or rname == "config_defaultContextualSearchPackageName":
        continue  # first definition wins; the package name is appended below
    seen.add(rname)
    blob = " ".join(b.strip() for b in body)
    if rtype == "bool":
        bm = re.search(r'\b(true|false)\b', blob)
        assert bm, f"Cannot parse bool {rname}: {blob}"
        lines.append(f'    <bool name="{rname}">{bm.group(1)}</bool>')
    elif rtype == "integer":
        im = re.search(r'\((-?\d+)\)|=\s*(-?\d+)|\b(-?\d+)\b', blob)
        assert im, f"Cannot parse int {rname}: {blob}"
        val = next(g for g in im.groups() if g is not None)
        lines.append(f'    <integer name="{rname}">{val}</integer>')
    elif rtype == "string":
        sm = re.search(r'"((?:[^"\\]|\\.)*)"', blob)
        assert sm is not None, f"Cannot parse string {rname}: {blob}"
        val = sm.group(1).replace('\\"', '"').replace('\\\\', '\\')
        lines.append(f'    <string name="{rname}" translatable="false">{sx.escape(val)}</string>')
    elif rtype == "array":
        am = re.search(r'\[(.*)\]', blob)
        assert am is not None, f"Cannot parse array {rname}: {blob}"
        items = re.findall(r'"((?:[^"\\]|\\.)*)"', am.group(1))
        lines.append(f'    <string-array name="{rname}" translatable="false">')
        for it in items:
            val = it.replace('\\"', '"').replace('\\\\', '\\')
            lines.append(f'        <item>{sx.escape(val)}</item>')
        lines.append('    </string-array>')
    else:
        raise ValueError(f"Unsupported resource type {rtype} for {rname}: {blob}")
# Enable Android's ContextualSearchManagerService for Circle to Search (Google App)
lines.append('    <string name="config_defaultContextualSearchPackageName" translatable="false">com.google.android.googlequicksearchbox</string>')
lines.append('</resources>')
open(dst_path, "w", encoding="utf-8").write("\n".join(lines) + "\n")
print(f"Generated {dst_path} with {len(lines)-3} lines")
PY

cat > "$OUT/overlay/GmsCoreOverlay/AndroidManifest.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<manifest xmlns:android="http://schemas.android.com/apk/res/android"
          package="com.nikgapps.overlay.gmscore">
    <application android:hasCode="false" />
    <overlay android:targetPackage="android"
             android:isStatic="true"
             android:priority="99" />
</manifest>
XML

cat > "$OUT/overlay/GmsCoreOverlay/Android.bp" <<'BP'
runtime_resource_overlay {
    name: "GmsCoreOverlay",
    product_specific: true,
}
BP

cat > "$OUT/Android.bp" <<'BP'
// Generated by ~/l24/port/scripts/setup-nikgapps.sh from NikGapps Core 17 (no EROFS APEX)

soong_namespace {
}

android_app_import {
    name: "PrebuiltGmsCoreVic",
    owner: "nikgapps",
    apk: "proprietary/product/priv-app/PrebuiltGmsCoreVic/PrebuiltGmsCoreVic.apk",
    overrides: ["PrebuiltGmsCoreQt", "PrebuiltGmsCoreRvc", "GmsCore"],
    preprocessed: true,
    presigned: true,
    dex_preopt: {
        enabled: false,
    },
    privileged: true,
    product_specific: true,
}

android_app_import {
    name: "Phonesky",
    owner: "nikgapps",
    apk: "proprietary/product/priv-app/Phonesky/Phonesky.apk",
    preprocessed: true,
    presigned: true,
    dex_preopt: {
        enabled: false,
    },
    privileged: true,
    product_specific: true,
}

android_app_import {
    name: "Velvet",
    owner: "nikgapps",
    apk: "proprietary/product/priv-app/Velvet/Velvet.apk",
    preprocessed: true,
    presigned: true,
    dex_preopt: {
        enabled: false,
    },
    privileged: true,
    product_specific: true,
}

prebuilt_etc {
    name: "com.google.android.googlequicksearchbox.xml",
    src: "proprietary/product/etc/permissions/com.google.android.googlequicksearchbox.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

android_app_import {
    name: "GoogleServicesFramework",
    owner: "nikgapps",
    apk: "proprietary/system_ext/priv-app/GoogleServicesFramework/GoogleServicesFramework.apk",
    preprocessed: true,
    presigned: true,
    dex_preopt: {
        enabled: false,
    },
    privileged: true,
    system_ext_specific: true,
}

android_app_import {
    name: "GoogleContactsSyncAdapter",
    owner: "nikgapps",
    apk: "proprietary/product/app/GoogleContactsSyncAdapter/GoogleContactsSyncAdapter.apk",
    preprocessed: true,
    presigned: true,
    dex_preopt: {
        enabled: false,
    },
    product_specific: true,
}

android_app_import {
    name: "GoogleCalendarSyncAdapter",
    owner: "nikgapps",
    apk: "proprietary/product/app/GoogleCalendarSyncAdapter/GoogleCalendarSyncAdapter.apk",
    preprocessed: true,
    presigned: true,
    dex_preopt: {
        enabled: false,
    },
    product_specific: true,
}

dex_import {
    name: "com.google.android.dialer.support",
    owner: "nikgapps",
    jars: ["proprietary/product/framework/com.google.android.dialer.support.jar"],
    product_specific: true,
}

dex_import {
    name: "com.google.android.maps",
    owner: "nikgapps",
    jars: ["proprietary/product/framework/com.google.android.maps.jar"],
    product_specific: true,
}

cc_prebuilt_library_shared {
    name: "libjni_latinimegoogle",
    owner: "nikgapps",
    compile_multilib: "both",
    check_elf_files: false,
    multilib: {
        lib32: {
            srcs: ["proprietary/product/lib/libjni_latinimegoogle.so"],
        },
        lib64: {
            srcs: ["proprietary/product/lib64/libjni_latinimegoogle.so"],
        },
    },
    prefer: true,
    product_specific: true,
}

cc_prebuilt_library_shared {
    name: "libgdx",
    owner: "nikgapps",
    compile_multilib: "64",
    check_elf_files: false,
    srcs: ["proprietary/product/lib64/libgdx.so"],
    prefer: true,
    product_specific: true,
}

prebuilt_etc {
    name: "default-permissions-nikgapps.xml",
    src: "proprietary/product/etc/default-permissions/default-permissions-nikgapps.xml",
    relative_install_path: "default-permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-privapp-permissions-google-p.xml",
    src: "proprietary/product/etc/permissions/NikGapps-privapp-permissions-google-p.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-privapp-permissions-google.xml",
    src: "proprietary/product/etc/permissions/NikGapps-privapp-permissions-google.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-split-permissions-google.xml",
    src: "proprietary/product/etc/permissions/NikGapps-split-permissions-google.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "com.google.android.gms.xml",
    src: "proprietary/product/etc/permissions/com.google.android.gms.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "com.android.vending.xml",
    src: "proprietary/product/etc/permissions/com.android.vending.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "com.google.android.dialer.support.xml",
    src: "proprietary/product/etc/permissions/com.google.android.dialer.support.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "com.google.android.maps.xml",
    src: "proprietary/product/etc/permissions/com.google.android.maps.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-privapp-permissions-google-se.xml",
    src: "proprietary/system_ext/etc/permissions/NikGapps-privapp-permissions-google-se.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    system_ext_specific: true,
}

prebuilt_etc {
    name: "com.google.android.gsf.xml",
    src: "proprietary/system_ext/etc/permissions/com.google.android.gsf.xml",
    relative_install_path: "permissions",
    filename_from_src: true,
    system_ext_specific: true,
}

prebuilt_etc {
    name: "gms_fsverity_cert.der",
    src: "proprietary/product/etc/security/fsverity/gms_fsverity_cert.der",
    relative_install_path: "security/fsverity",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "play_store_fsi_cert.der",
    src: "proprietary/product/etc/security/fsverity/play_store_fsi_cert.der",
    relative_install_path: "security/fsverity",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "google.xml",
    src: "proprietary/product/etc/sysconfig/google.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "google_build.xml",
    src: "proprietary/product/etc/sysconfig/google_build.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "d2d_cable_migration_feature.xml",
    src: "proprietary/product/etc/sysconfig/d2d_cable_migration_feature.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-google-hiddenapi-package-whitelist.xml",
    src: "proprietary/product/etc/sysconfig/NikGapps-google-hiddenapi-package-whitelist.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-google-install-constraints-package-allowlist.xml",
    src: "proprietary/product/etc/sysconfig/NikGapps-google-install-constraints-package-allowlist.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "NikGapps-google-staged-installer-whitelist.xml",
    src: "proprietary/product/etc/sysconfig/NikGapps-google-staged-installer-whitelist.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "contextual_search.xml",
    src: "proprietary/product/etc/sysconfig/contextual_search.xml",
    relative_install_path: "sysconfig",
    filename_from_src: true,
    product_specific: true,
}

prebuilt_etc {
    name: "nikgapps.rc",
    src: "proprietary/product/etc/init/nikgapps.rc",
    relative_install_path: "init",
    filename_from_src: true,
    product_specific: true,
}
BP

cat > "$OUT/nikgapps-vendor.mk" <<'MK'
# Generated by ~/l24/port/scripts/setup-nikgapps.sh from NikGapps Core 17 (no EROFS APEX)

PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH) \
    $(LOCAL_PATH)/overlay/GmsCoreOverlay

PRODUCT_PACKAGES += \
    PrebuiltGmsCoreVic \
    Phonesky \
    Velvet \
    com.google.android.googlequicksearchbox.xml \
    GoogleServicesFramework \
    GoogleContactsSyncAdapter \
    GoogleCalendarSyncAdapter \
    com.google.android.dialer.support \
    com.google.android.maps \
    libjni_latinimegoogle \
    libgdx \
    GmsCoreOverlay \
    default-permissions-nikgapps.xml \
    NikGapps-privapp-permissions-google-p.xml \
    NikGapps-privapp-permissions-google.xml \
    NikGapps-split-permissions-google.xml \
    com.google.android.gms.xml \
    com.android.vending.xml \
    com.google.android.dialer.support.xml \
    com.google.android.maps.xml \
    NikGapps-privapp-permissions-google-se.xml \
    com.google.android.gsf.xml \
    gms_fsverity_cert.der \
    play_store_fsi_cert.der \
    google.xml \
    google_build.xml \
    d2d_cable_migration_feature.xml \
    NikGapps-google-hiddenapi-package-whitelist.xml \
    NikGapps-google-install-constraints-package-allowlist.xml \
    NikGapps-google-staged-installer-whitelist.xml \
    contextual_search.xml \
    nikgapps.rc

# Google app assistant eligibility, as the NikGapps GoogleSearch addon sets it
PRODUCT_PRODUCT_PROPERTIES += \
    ro.opa.eligible_device=true
MK

echo "vendor/nikgapps populated at $OUT"
du -sh "$OUT"
