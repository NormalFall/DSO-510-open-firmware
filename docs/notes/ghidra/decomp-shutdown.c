openjdk version "25.0.5.1" 2026-11-17
OpenJDK Runtime Environment (nix) (build 25.0.5.1+2)
OpenJDK 64-Bit Server VM (nix) (build 25.0.5.1+2, mixed mode)
INFO  Using log config file: jar:file:/nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Framework/Generic/lib/Generic.jar!/generic.log4j.xml (LoggingInitialization)  
INFO  Using log file: /home/normal/.config/ghidra/ghidra_12.2_NIX/application.log (LoggingInitialization)  
INFO  Loading user preferences: /home/normal/.config/ghidra/ghidra_12.2_NIX/preferences (Preferences)  
INFO  Searching for classes... (ClassSearcher)  
INFO  Class search complete (867 ms) (ClassSearcher)  
INFO  Initializing SSL Context (DefaultSSLContextInitializer)  
INFO  Initializing Random Number Generator... (SecureRandomFactory)  
INFO  Random Number Generator initialization complete: NativePRNGNonBlocking (SecureRandomFactory)  
ERROR No readable OS CA certificate bundle found among known Linux/BSD locations.
The process may lack read permission, the ca-certificates package may not
be installed (common in minimal container images), or this OS distro's layout
isn't currently supported.
 (UnixSystemTrustKeyStoreUtil)  
INFO  Loaded 118 trusted CA certificates from the Java default trust store. (DefaultTrustManagerFactory)  
INFO  Headless startup complete (1686 ms) (AnalyzeHeadless)  
INFO  Class searcher loaded 60 extension points (19 false positives) (ClassSearcher)  
INFO  HEADLESS Script Paths:
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/SystemEmulation/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Debug/Debugger/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Processors/Atmel/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/DecompilerDependent/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/WildcardAssembler/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/Decompiler/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/MicrosoftCodeAnalyzer/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/VersionTracking/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Processors/DATA/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/FunctionID/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Processors/JVM/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/Base/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/BytePatterns/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/Swift/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Debug/Debugger-rmi-trace/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/PyGhidra/ghidra_scripts
    /home/normal/Code/DSO510/ghidra-scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/GnuDemangler/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/PDB/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Processors/8051/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/BSim/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Features/FileFormats/ghidra_scripts
    /nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Processors/PIC/ghidra_scripts (HeadlessAnalyzer)  
INFO  HEADLESS: execution starts (HeadlessAnalyzer)  
INFO  Opening existing project: /home/normal/Code/DSO510/ghidra-projects/dso510 (HeadlessAnalyzer)  
INFO  Opening project: /home/normal/Code/DSO510/ghidra-projects/dso510 (HeadlessProject)  
INFO  REPORT: Processing project file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
INFO  REPORT: Execute script: DecompileAt.java '0x0801b218'  (HeadlessAnalyzer)  
INFO  SCRIPT: /home/normal/Code/DSO510/ghidra-scripts/DecompileAt.java (HeadlessAnalyzer)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== shutdown_or_poweroff @ 0801b218 size=1522 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void shutdown_or_poweroff(int param_1)

{
  bool bVar1;
  undefined2 uVar2;
  uint *puVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  uint uVar13;
  uint uVar14;
  uint uVar15;
  uint uVar16;
  uint uVar17;
  uint local_24;
  uint local_20;
  uint local_1c;
  uint local_18;
  uint local_14;
  uint local_10;
  uint local_c;
  uint local_8;
  uint local_4;
  
  _DAT_40005c40 = _DAT_40005c40 | 2;
  _DAT_40005c60 = _DAT_40005c60 | 2;
  _DAT_40014c34 = 0;
  _DAT_200003c0 = 0;
  puVar3 = (uint *)app_malloc(0x200);
  if (puVar3 != (uint *)0x0) {
    if (param_1 == 0x55) {
      uVar16 = (_DAT_200000e8 & 0xff) << 8;
      uVar10 = (_DAT_200000e8 >> 0x10) << 0x18;
      local_c = (uint)DAT_200000f4 << 0x18;
      local_20 = (uint)DAT_200003b9 << 0x18;
      uVar15 = (uint)DAT_200000ed << 0x10;
      uVar14 = (uint)DAT_200003b8 << 0x10;
      local_24 = _DAT_200000ee & 0xffff0000;
      local_10 = (uint)DAT_200002e9 << 0x18;
      local_14 = (uint)DAT_200002e8 << 0x10;
      uVar8 = _DAT_200003b4 & 0xff000000;
      uVar13 = (_DAT_200000e8 >> 8 & 0xff) << 0x10;
      local_8 = (uint)DAT_200000ec << 8;
      local_18 = (_DAT_200003b4 >> 8 & 0xff) << 8;
      local_1c = (_DAT_200003b4 >> 0x10 & 0xff) << 0x10;
      local_4 = (uint)_DAT_20000108;
      uVar5 = _DAT_200000e8 >> 0x18;
      uVar11 = _DAT_200000ee & 0xffff;
      uVar12 = (uint)DAT_200002e0;
      uVar4 = _DAT_200003b4 & 0xff;
      uVar17 = (uint)DAT_200002e1 << 8;
      uVar9 = 0x55;
    }
    else {
      DAT_200000f4 = 0xb;
      local_4 = 0x105;
      _DAT_200002e8 = 0x1e32;
      _DAT_200002e4 = 1000;
      _DAT_200003b4 = 0x56401;
      local_8 = 0x100;
      local_c = 0xb000000;
      local_14 = 0x320000;
      local_10 = 0x1e000000;
      local_18 = 0x6400;
      local_1c = 0x50000;
      local_24 = 0;
      _DAT_200000e8 = 0x500;
      uVar4 = 1;
      _DAT_20000108 = 0x105;
      uVar8 = 0;
      uVar9 = 0xaa;
      uVar17 = 0;
      uVar12 = 1;
      uVar11 = 0;
      local_20 = 0;
      uVar14 = 0;
      uVar15 = 0;
      uVar5 = 0;
      uVar10 = 0;
      uVar13 = 0x50000;
      uVar16 = 0;
      _DAT_200000ec = 1;
      _DAT_200000ee = 0;
      _DAT_200002e0 = 1;
      _DAT_200003b8 = 0;
    }
    *puVar3 = uVar9 | uVar16 | uVar13 | uVar10;
    puVar3[2] = uVar5 | local_8 | uVar14 | local_20;
    puVar3[3] = local_24 | uVar11;
    puVar3[1] = uVar5 | local_8 | uVar15 | local_c;
    puVar3[4] = uVar17 | uVar12 | local_14 | local_10;
    puVar3[5] = _DAT_200002e4;
    puVar3[6] = uVar4 | local_18 | local_1c | uVar8;
    uVar4 = (uint)DAT_2000027a;
    puVar3[7] = local_4 | local_1c | uVar8;
    uVar2 = _DAT_20000278;
    puVar3[8] = _DAT_20000202;
    puVar3[9] = _DAT_20000206;
    puVar3[10] = _DAT_2000020a;
    puVar3[0xb] = _DAT_2000020e;
    puVar3[0xc] = _DAT_20000212;
    puVar3[0xd] = _DAT_20000216;
    puVar3[0xe] = _DAT_2000021a;
    puVar3[0xf] = _DAT_2000021e;
    puVar3[0x10] = _DAT_20000222;
    puVar3[0x11] = _DAT_20000226;
    puVar3[0x12] = _DAT_2000022a;
    puVar3[0x13] = _DAT_2000022e;
    puVar3[0x14] = _DAT_20000232;
    puVar3[0x15] = _DAT_20000236;
    puVar3[0x16] = _DAT_2000023a;
    puVar3[0x17] = _DAT_2000023e;
    puVar3[0x18] = _DAT_20000242;
    puVar3[0x19] = _DAT_20000246;
    puVar3[0x1a] = _DAT_2000024a;
    puVar3[0x1b] = _DAT_2000024e;
    puVar3[0x1c] = _DAT_20000252;
    puVar3[0x1d] = _DAT_20000256;
    puVar3[0x1e] = _DAT_2000025a;
    puVar3[0x1f] = _DAT_2000025e;
    puVar3[0x20] = _DAT_20000262;
    puVar3[0x21] = _DAT_20000266;
    puVar3[0x22] = _DAT_2000026a;
    puVar3[0x23] = _DAT_2000026e;
    puVar3[0x24] = _DAT_20000272;
    uVar5 = CONCAT22(uVar2,_DAT_20000276);
    puVar3[0x25] = uVar5;
    puVar3[0x26] = (uVar5 & 0xff00ff00 | (uint)(byte)uVar2 << 0x10) + uVar4;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      isIRQinterruptsEnabled();
    }
    disableIRQinterrupts();
    _DAT_40022004 = 0xcdef89ab;
    _DAT_40022044 = 0xcdef89ab;
    iVar7 = 0;
    do {
      *(undefined2 *)(iVar7 + 0x20001488) = *(undefined2 *)(&DAT_08006000 + iVar7);
      *(undefined2 *)(iVar7 + 0x2000148a) = *(undefined2 *)(iVar7 + 0x8006002);
      iVar6 = iVar7 + 0x20;
      *(undefined2 *)(iVar7 + 0x2000148c) = *(undefined2 *)(&DAT_08006004 + iVar7);
      *(undefined2 *)(iVar7 + 0x2000148e) = *(undefined2 *)(iVar7 + 0x8006006);
      *(undefined2 *)(iVar7 + 0x20001490) = *(undefined2 *)(&DAT_08006008 + iVar7);
      *(undefined2 *)(iVar7 + 0x20001492) = *(undefined2 *)(iVar7 + 0x800600a);
      *(undefined2 *)(iVar7 + 0x20001494) = *(undefined2 *)(&DAT_0800600c + iVar7);
      *(undefined2 *)(iVar7 + 0x20001496) = *(undefined2 *)(iVar7 + 0x800600e);
      *(undefined2 *)(iVar7 + 0x20001498) = *(undefined2 *)(&DAT_08006010 + iVar7);
      *(undefined2 *)(iVar7 + 0x2000149a) = *(undefined2 *)(iVar7 + 0x8006012);
      *(undefined2 *)(iVar7 + 0x2000149c) = *(undefined2 *)(&DAT_08006014 + iVar7);
      *(undefined2 *)(iVar7 + 0x2000149e) = *(undefined2 *)(iVar7 + 0x8006016);
      *(undefined2 *)(iVar7 + 0x200014a0) = *(undefined2 *)(&DAT_08006018 + iVar7);
      *(undefined2 *)(iVar7 + 0x200014a2) = *(undefined2 *)(iVar7 + 0x800601a);
      *(undefined2 *)(iVar7 + 0x200014a4) = *(undefined2 *)(&DAT_0800601c + iVar7);
      *(undefined2 *)(iVar7 + 0x200014a6) = *(undefined2 *)(iVar7 + 0x800601e);
      iVar7 = iVar6;
    } while (iVar6 != 0x800);
    iVar7 = 0;
    do {
      if ((((*(short *)(iVar7 * 2 + 0x20001488) != -1) ||
           (iVar6 = iVar7 * 2, *(short *)(iVar6 + 0x2000148a) != -1)) ||
          (*(short *)(iVar6 + 0x2000148c) != -1)) || (*(short *)(iVar6 + 0x2000148e) != -1)) {
        if ((_DAT_4002200c & 1) != 0) {
          iVar7 = 0x40000000;
          goto LAB_0801b5ec;
        }
        if (((int)(_DAT_4002200c << 0x1d) < 0) || ((int)(_DAT_4002200c << 0x1b) < 0))
        goto LAB_0801b59c;
        goto LAB_0801b5a2;
      }
      iVar7 = iVar7 + 4;
    } while (iVar7 != 0x80);
    iVar7 = 0;
    do {
      iVar6 = FUN_080247e8(&DAT_08006000 + iVar7,*(undefined2 *)((int)puVar3 + iVar7));
      if (iVar6 != 3) goto LAB_0801b798;
      iVar7 = iVar7 + 2;
    } while (iVar7 != 0x100);
LAB_0801b770:
    _DAT_40022010 = _DAT_40022010 | 0x80;
    _DAT_40022050 = _DAT_40022050 | 0x80;
LAB_0801b798:
    if (DAT_200003d8 == '\0') {
      (*_DAT_200003c8)(0);
    }
    else if ((uint)((int)puVar3 - _DAT_200003d0) >> 0xc < 0x2d) {
      uVar4 = (uint)((int)puVar3 - _DAT_200003d0) >> 5;
      uVar5 = (uint)*(ushort *)(_DAT_200003d4 + uVar4 * 2);
      if (uVar5 != 0) {
        memset(_DAT_200003d4 + uVar4 * 2,uVar5 << 1);
      }
    }
  }
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
LAB_0801b5ec:
  if ((_DAT_4002200c & 1) != 0) {
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -1;
      goto LAB_0801b6a6;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -2;
      goto LAB_0801b6a6;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -3;
      goto LAB_0801b6a6;
    }
    iVar7 = iVar7 + -4;
    if (iVar7 == 0) goto LAB_0801b798;
    goto LAB_0801b5ec;
  }
LAB_0801b6a6:
  if ((int)(_DAT_4002200c << 0x1d) < 0) {
    iVar6 = 1;
  }
  else {
    iVar6 = 2;
    if (-1 < (int)(_DAT_4002200c << 0x1b)) {
      iVar6 = 3;
    }
  }
  if (iVar7 == 1) goto LAB_0801b798;
  if ((iVar6 - 1U & 7) < 2) {
LAB_0801b59c:
    _DAT_4002200c = 0x14;
  }
LAB_0801b5a2:
  _DAT_40022014 = &DAT_08006000;
  if ((_DAT_4002200c & 1) == 0) {
    uVar4 = _DAT_4002200c << 0x1d;
    uVar5 = uVar4;
    if ((int)uVar4 >= 0) {
      uVar5 = _DAT_4002200c;
    }
    if ((int)uVar4 < 0 || (int)(uVar5 << 0x1b) < 0) goto LAB_0801b78c;
    _DAT_40022010 = _DAT_40022010 & 0xfffffffd | 0x40;
LAB_0801b73a:
    iVar7 = 0;
    do {
      *(undefined2 *)(iVar7 + 0x20001488) = *(undefined2 *)((int)puVar3 + iVar7);
      *(undefined2 *)(iVar7 + 0x2000148a) = *(undefined2 *)((int)puVar3 + iVar7 + 2);
      iVar6 = iVar7 + 8;
      *(undefined2 *)(iVar7 + 0x2000148c) = *(undefined2 *)((int)puVar3 + iVar7 + 4);
      *(undefined2 *)(iVar7 + 0x2000148e) = *(undefined2 *)((int)puVar3 + iVar7 + 6);
      iVar7 = iVar6;
    } while (iVar6 != 0x100);
    iVar7 = 0;
    do {
      iVar6 = FUN_080247e8(&DAT_08006000 + iVar7,*(undefined2 *)(iVar7 + 0x20001488));
      if (iVar6 != 3) goto LAB_0801b798;
      iVar7 = iVar7 + 2;
    } while (iVar7 != 0x800);
    goto LAB_0801b770;
  }
  iVar7 = 0x40000000;
  do {
    if ((_DAT_4002200c & 1) == 0) {
LAB_0801b710:
      if (-1 < (int)(_DAT_4002200c << 0x1d)) {
        iVar6 = 2;
        if (-1 < (int)(_DAT_4002200c << 0x1b)) {
          iVar6 = 3;
        }
        if (iVar7 != 1) {
          _DAT_40022010 = _DAT_40022010 & 0xfffffffd | 0x40;
          if (iVar6 == 3) goto LAB_0801b73a;
          goto LAB_0801b798;
        }
      }
LAB_0801b78c:
      _DAT_40022010 = _DAT_40022010 & 0xfffffffd | 0x40;
      goto LAB_0801b798;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -1;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -2;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -3;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -4;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -5;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -6;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -7;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -8;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -9;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -10;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -0xb;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -0xc;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -0xd;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -0xe;
      goto LAB_0801b710;
    }
    if ((_DAT_4002200c & 1) == 0) {
      iVar7 = iVar7 + -0xf;
      goto LAB_0801b710;
    }
    iVar7 = iVar7 + -0x10;
    if (iVar7 == 0) goto LAB_0801b78c;
  } while( true );
}

 (GhidraScript)  
INFO  REPORT: Save succeeded for processed file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
