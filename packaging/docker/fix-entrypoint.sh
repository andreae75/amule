#!/bin/sh
# NeRvOuX: adapt the ngosang/amule start-up script to the password format of current aMule.
#
# amuled replaces ECPassword in amule.conf with ECPasswordVerifier. The script sets GUI_PWD by
# editing the ECPassword line and takes amuleapi's password from it, so from the second start on
# a changed GUI_PWD is ignored, amuleapi gets an empty password and the web UI and the API stay
# down. Put the line back when GUI_PWD is set: amuled reads it as a newer password and converts
# it again. Without GUI_PWD, keep the password amuleapi.conf has.
set -e
F=/home/amule/amule-config.sh
if [ "$(grep -c '^AMULE_EC_HASH=' $F)" != 1 ]; then
	echo "$F has changed: see whether this fix is still needed" >&2
	exit 1
fi
sed -i -e '/^AMULE_EC_HASH=/i\
if [ -n "${GUI_PWD}" ] \&\& ! grep -q "^ECPassword=" "${AMULE_CONF}"; then\
    sed -i "/^\\[ExternalConnect\\]/a ECPassword=${AMULE_GUI_ENCODED_PWD}" "${AMULE_CONF}"\
fi' -e '/^AMULE_EC_HASH=/a\
if [ -z "${AMULE_EC_HASH}" ]; then\
    AMULE_EC_HASH=$(sed -n "s/^PasswordMD5=//p" "${AMULEAPI_CONF}" 2>/dev/null | head -n 1)\
fi' $F
sh -n $F
