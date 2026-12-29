# . evo/app/env.sh (from the repo's folder; on Alpine in the container, `distrobox enter flowce`): where the Evo's tools are, and `app`, which builds
# out/flowce.evapp in half a minute (errors only, then its size). README.md: how to get the tools.
export KB=${KB:-$HOME/Projects/flowce-bench}; ET=$KB/evo-tools; ARM=${ARM:-$ET/arm/root/bin}
export PYTHONPATH=$ET/uc NM=$ARM/arm-none-eabi-nm
app(){ JOBS=${JOBS:-10} APP=1 SDK=evo/rEVOluTIon ARM=$ARM bash evo/math/build.sh > $ET/ap.log 2>&1; grep -E 'error|undefined' $ET/ap.log | cut -c1-190 | head -30; tail -2 $ET/ap.log; }
