#!/bin/bash
# InstallShield cabinets -> plain files. Runs in WSL, no root needed.
cd ~/zt || exit 1
for d in *.deb; do dpkg -x "$d" root; done
export LD_LIBRARY_PATH=$HOME/zt/root/usr/lib/x86_64-linux-gnu
U=$HOME/zt/root/usr/bin/unshield
W=${1:?dossier de travail contenant discs/}
mkdir -p $W/cab
( $U -d $W/cab/zeus1 x $W/discs/zeus/DATA1.CAB > $W/cab/zeus1.log 2>&1; echo zeus1 $? ) &
( $U -d $W/cab/zeusu x $W/discs/zeus/_USER1.CAB > $W/cab/zeusu.log 2>&1; echo zeusu $? ) &
( $U -d $W/cab/pos x $W/discs/poseidon/data1.cab > $W/cab/pos.log 2>&1; echo pos $? ) &
wait
tail -n 2 $W/cab/*.log
