# V04.2a static FMU integration

Place a real AArch64 PIC static archive named libvirtualExtruderPinnFMU_fmi2.a here, or configure FMU_STATIC_ARCHIVE with its absolute path. A shared object renamed to .a is not supported. The archive must define fmi2GetVersion and include its required static object dependencies. Build with a toolchain and C++ runtime compatible with Corner. No dummy FMI implementation is supplied.

Stage 1 calls fmi2GetVersion directly and checks for 2.0 (Error 115 otherwise). Stage 3 remains MV-to-PV loopback. No external FMU file is opened. Verify final UPG.SO defines fmi2GetVersion and has no FMU shared-library DT_NEEDED entry. Real target testing is required.
