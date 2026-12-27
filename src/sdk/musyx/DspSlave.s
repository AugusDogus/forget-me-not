# The PowerPC loads this compiled MusyX program into the DSP's instruction RAM.
.data
.balign 32
.global dspSlave
.type dspSlave, @object
dspSlave:
    .incbin "musyx.bin"
.size dspSlave, . - dspSlave
