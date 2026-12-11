#!/bin/bash
# ─────────────────────────────────────────────────────────────────────────────
#  PhantomSDR-Plus  –  setup-rsp1a.sh
#  Install every driver the SDRplay RSP1A (and its clones) can run on, so that
#  all three RSP1A launchers work — start-rsp1a.sh, start-rsp1a-soapymiri.sh
#  and start-rsp1a-mirisdr.sh:
#
#    1. build dependencies and SoapySDR, from the distribution's packages
#    2. libmirisdr-5 (with its miri_sdr tool) and SoapyMiri, built from source
#       (no distribution has them)
#    3. rx_tools (rx_sdr), built from source unless rx_sdr is already on PATH
#    3b. SoapySDRPlay, built from source when SDRplay's own API is installed
#       (it cannot be built without it, and the API itself is SDRplay's
#       closed download from sdrplay.com, which we may not install for you)
#    4. the msi2500 / msi001 kernel drivers blacklisted — they claim the RSP1A
#       as a V4L2 radio before libusb can open it
#    5. a udev rule, so the receiver runs without sudo
#
#  libmirisdr-5 is the reverse-engineered driver for the Mirics MSi2500/MSi001
#  chips inside the RSP1 and RSP1A. It needs no background service and no root.
#  SDRplay's own closed API (driver=sdrplay, see instructions-for-rsp1a) is
#  the other way to run the RSP1A; start-rsp1a.sh uses it instead when it is
#  installed, so stations already set up that way keep working.
#
#  Called by install.sh option 3 (and the Fedora / Arch / openSUSE installers),
#  and can be run on its own on a station that is already installed:
#
#    ./setup-rsp1a.sh
#
#  Idempotent — safe to re-run. Sources are cloned into sdr_drivers/ (not
#  tracked by git). Run it as your normal user: it calls sudo itself for the
#  parts that need root. The shared steps and the SDR_* overrides are in
#  setup-sdr-common.sh.
# ─────────────────────────────────────────────────────────────────────────────
# shellcheck source=setup-sdr-common.sh
. "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/setup-sdr-common.sh"

sdr_install_deps "" "" "" ""

sdr_build libmirisdr-5 https://github.com/ericek111/libmirisdr-5
sdr_build SoapyMiri    https://github.com/ericek111/SoapyMiri
sdr_build_rx_tools

sdr_blacklist_modules /etc/modprobe.d/blacklist-msi2500.conf msi2500 msi001

# The Mirics IDs libmirisdr-5 knows: RSP1, RSP1A, RSP2.
sdr_udev_rule /etc/udev/rules.d/70-rsp1a.rules \
    "SDRplay RSP1 / RSP1A / RSP2 (libmirisdr-5) — allow rx_sdr and miri_sdr to open it without sudo." \
    1df7:2500 1df7:3000 1df7:3010

sdr_require_driver soapyMiri
command -v miri_sdr >/dev/null 2>&1 || die "miri_sdr is not on PATH after building libmirisdr-5."

# SoapySDRPlay (driver=sdrplay) needs SDRplay's closed API, which comes only
# from sdrplay.com with a licence to accept. Built when the API is there;
# otherwise say where to get it — the open drivers above run the RSP1A anyway.
sdrplay_api_present() {
    ls /usr/local/lib/libsdrplay_api.so* /usr/lib/libsdrplay_api.so* \
       /usr/lib64/libsdrplay_api.so* /opt/sdrplay_api/lib/libsdrplay_api.so* >/dev/null 2>&1
}
SDRPLAY_DONE=0
if sdrplay_api_present; then
    # Last on purpose: if this build fails, the open drivers, the blacklist
    # and the udev rule above are already in place.
    sdr_build SoapySDRPlay https://github.com/pothosware/SoapySDRPlay3
    sdr_require_driver sdrplay
    SDRPLAY_DONE=1
else
    echo ""
    yellow "── SoapySDRPlay: skipped — SDRplay's API is not installed ──"
    echo "   start-rsp1a.sh then runs on the open driver (SoapyMiri), and"
    echo "   start-rsp1a-soapymiri.sh / start-rsp1a-mirisdr.sh need nothing more."
    echo "   For SDRplay's own driver as well: download the API for Linux from"
    echo "   https://www.sdrplay.com/downloads/ , run its installer (accept the"
    echo "   licence), then run ./setup-rsp1a.sh again."
fi
echo ""
green "SDRplay RSP1A ready. Plug it in, then start it with one of:"
if [ "$SDRPLAY_DONE" = 1 ]; then
    echo "    ./start-rsp1a.sh             SDRplay API (default)"
else
    echo "    ./start-rsp1a.sh             SoapyMiri until SDRplay's API is installed (default)"
fi
echo "    ./start-rsp1a-soapymiri.sh   always rx_sdr + SoapyMiri"
echo "    ./start-rsp1a-mirisdr.sh     always miri_sdr, 8-bit"
