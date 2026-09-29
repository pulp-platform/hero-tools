# Carfield

## Platform

Carfield is a mixed-criticality platform built around Cheshire, with a number of safety/security and predictability features. You can find more informations on the [Github Repository](https://github.com/pulp-platform/carfield).

Carfield is available in two flavors:
- With a Spatz cluster [ck/hero-ci/spatz-fence](https://github.com/pulp-platform/carfield/tree/ck/hero-ci/spatz-fence)
- With a Snitch cluster [ck/hero-ci/spatz-fence](https://github.com/pulp-platform/carfield/tree/ck/hero-ci/snitch-fence)

## Building the bitstream

The following wraps the different make commands to build a bitstream:

```bash
make hero-carfield-snitch-bit-all
```

## Booting

At IIS, we have multiple FPGAs. To boot Carfield you need to set the proper MAC address for the FPGA you are using:

```bash
source ${HERO_ROOT}/scripts
# Pick your FPGA
source $HERO_ROOT/scripts/vcu118-01.sh
# This sets $XILINX_MAC_ADDR etc.
# Now, write it in the device tree
cd platforms/carfield_snitch
sed -i -e "s/\[ .* \]/${XILINX_MAC_ADDR}/" sw/boot/mac_address.dtsi
# You can also set the URL of your file server if you want to boot over FTP
printf "remote-boot = \"129.132.4.165:$USER/uImage-carfield-hero\";" > sw/boot/remote_boot.dtsi
# Build the device-tree
make `pwd`/sw/boot/carfield_bd_vcu118.dtb
# Now, link the Hero Buildroot images where Carfield's FPGA flow expects them
ln -s $HERO_ROOT/buildroot/output/hero-carfield-cmo/images sw/boot/install64
# You can now flash your FPGA (XILINX_BOOT_ETH sets if you want to flash the Linux image or boot over ethernet)
make car-xil-flash XILINX_BOARD=vcu118 VIVADO_MODE=batch XILINX_BOOT_ETH=1 XILINX_HOST=weissenstein XILINX_PORT=10184
# You can then program the FPGA
make car-xil-program XILINX_BOARD=vcu118 VIVADO_MODE=batch XILINX_BOOT_ETH=1 XILINX_HOST=weissenstein XILINX_PORT=10184
```
