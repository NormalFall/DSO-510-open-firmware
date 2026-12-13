openjdk version "25.0.5.1" 2026-11-17
OpenJDK Runtime Environment (nix) (build 25.0.5.1+2)
OpenJDK 64-Bit Server VM (nix) (build 25.0.5.1+2, mixed mode)
INFO  Using log config file: jar:file:/nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Framework/Generic/lib/Generic.jar!/generic.log4j.xml (LoggingInitialization)  
INFO  Using log file: /home/normal/.config/ghidra/ghidra_12.2_NIX/application.log (LoggingInitialization)  
INFO  Loading user preferences: /home/normal/.config/ghidra/ghidra_12.2_NIX/preferences (Preferences)  
INFO  Searching for classes... (ClassSearcher)  
INFO  Class search complete (872 ms) (ClassSearcher)  
INFO  Initializing SSL Context (DefaultSSLContextInitializer)  
INFO  Initializing Random Number Generator... (SecureRandomFactory)  
INFO  Random Number Generator initialization complete: NativePRNGNonBlocking (SecureRandomFactory)  
ERROR No readable OS CA certificate bundle found among known Linux/BSD locations.
The process may lack read permission, the ca-certificates package may not
be installed (common in minimal container images), or this OS distro's layout
isn't currently supported.
 (UnixSystemTrustKeyStoreUtil)  
INFO  Loaded 118 trusted CA certificates from the Java default trust store. (DefaultTrustManagerFactory)  
INFO  Headless startup complete (1772 ms) (AnalyzeHeadless)  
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
INFO  REPORT: Execute script: DecompileAt.java '0x080250bc' '0x080252c4' '0x080247e8'  (HeadlessAnalyzer)  
INFO  SCRIPT: /home/normal/Code/DSO510/ghidra-scripts/DecompileAt.java (HeadlessAnalyzer)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_080250bc @ 080250bc size=518 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_080250bc(void)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  uint uVar4;
  bool bVar5;
  
  _DAT_40022008 = 0xcdef89ab;
  do {
    if (0x7fffffff < _DAT_40022010 << 0x16) break;
  } while (-1 < (int)(_DAT_40022010 << 0x16));
  uVar3 = 0;
  _DAT_40022010 = _DAT_40022010 | 0x60;
  if ((_DAT_4002201c & 2) == 0) {
    uVar3 = 0xa5;
  }
  if ((_DAT_4002200c & 1) == 0) {
    if ((int)(_DAT_4002200c << 0x1d) < 0) {
      uVar4 = 0xffffffdf;
    }
    else {
      iVar1 = 2;
      if (-1 < (int)(_DAT_4002200c << 0x1b)) {
        iVar1 = 3;
      }
LAB_080251f6:
      _DAT_40022010 = _DAT_40022010 & 0xffffffdf;
      if ((_DAT_4002201c & 2) != 0 || iVar1 != 3) {
        return;
      }
      _DAT_40022010 = _DAT_40022010 | 0x10;
      _DAT_1ffff800 = uVar3;
      if ((_DAT_4002200c & 1) == 0) {
LAB_0802522e:
        uVar4 = 0xffffffef;
      }
      else {
        iVar2 = -0x100000;
        do {
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          bVar5 = (_DAT_4002200c & 1) == 0;
          uVar4 = 0;
          if (!bVar5) {
            uVar4 = _DAT_4002200c;
          }
          if (bVar5 || (uVar4 & 1) == 0) goto LAB_0802522e;
          iVar2 = iVar2 + 0x10;
          uVar4 = 0xffffffef;
        } while (iVar2 != 0);
      }
    }
  }
  else {
    iVar2 = 0x40000000;
    do {
      if ((_DAT_4002200c & 1) == 0) {
LAB_080251e0:
        if ((int)(_DAT_4002200c << 0x1d) < 0) {
          iVar1 = 1;
        }
        else {
          iVar1 = 2;
          if (-1 < (int)(_DAT_4002200c << 0x1b)) {
            iVar1 = 3;
          }
        }
        if (iVar2 != 1) goto LAB_080251f6;
        uVar4 = 0xffffffdf;
        goto LAB_0802523a;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -1;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -2;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -3;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -4;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -5;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -6;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -7;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -8;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -9;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -10;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -0xb;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -0xc;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -0xd;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -0xe;
        goto LAB_080251e0;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar2 = iVar2 + -0xf;
        goto LAB_080251e0;
      }
      iVar2 = iVar2 + -0x10;
    } while (iVar2 != 0);
    uVar4 = 0xffffffdf;
  }
LAB_0802523a:
  _DAT_40022010 = _DAT_40022010 & uVar4;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_080252c4 @ 080252c4 size=236 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_080252c4(void)

{
  uint uVar1;
  int iVar2;
  bool bVar3;
  
  _DAT_40022008 = 0xcdef89ab;
  do {
    if (0x7fffffff < _DAT_40022010 << 0x16) break;
  } while (-1 < (int)(_DAT_40022010 << 0x16));
  _DAT_1ffff810 = 0xfe;
  if ((_DAT_4002200c & 1) != 0) {
    iVar2 = -0x100000;
    while( true ) {
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if (bVar3 || (uVar1 & 1) == 0) break;
      bVar3 = (_DAT_4002200c & 1) == 0;
      uVar1 = 0;
      if (!bVar3) {
        uVar1 = _DAT_4002200c;
      }
      if ((bVar3 || (uVar1 & 1) == 0) || (iVar2 = iVar2 + 0x10, iVar2 == 0)) break;
    }
  }
  _DAT_40022010 = _DAT_40022010 & 0xffffffef;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_080247e8 @ 080247e8 size=928 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_080247e8(undefined2 *param_1,undefined2 param_2)

{
  undefined4 uVar1;
  uint uVar2;
  uint *puVar3;
  int iVar4;
  
  if (((uint)param_1 & 0xfff80000) == 0x8080000) {
    _DAT_40022050 = _DAT_40022050 | 1;
    *param_1 = param_2;
    if ((_DAT_4002204c & 1) == 0) {
      puVar3 = (uint *)&DAT_40022050;
      if ((int)(_DAT_4002204c << 0x1d) < 0) {
        uVar1 = 1;
        goto LAB_08024b7e;
      }
      uVar2 = _DAT_4002204c;
LAB_08024898:
      uVar1 = 2;
      if (-1 < (int)(uVar2 << 0x1b)) {
        uVar1 = 3;
      }
      goto LAB_08024b7e;
    }
    iVar4 = 0x100000;
    do {
      if ((_DAT_4002204c & 1) == 0) {
LAB_08024b1c:
        if ((int)(_DAT_4002204c << 0x1d) < 0) {
          uVar1 = 1;
        }
        else {
          uVar1 = 2;
          if (-1 < (int)(_DAT_4002204c << 0x1b)) {
            uVar1 = 3;
          }
        }
        if (iVar4 != 1) {
          puVar3 = (uint *)&DAT_40022050;
          goto LAB_08024b7e;
        }
        break;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -1;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -2;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -3;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -4;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -5;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -6;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -7;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -8;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -9;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -10;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -0xb;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -0xc;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -0xd;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -0xe;
        goto LAB_08024b1c;
      }
      if ((_DAT_4002204c & 1) == 0) {
        iVar4 = iVar4 + -0xf;
        goto LAB_08024b1c;
      }
      iVar4 = iVar4 + -0x10;
    } while (iVar4 != 0);
    puVar3 = (uint *)&DAT_40022050;
  }
  else if (((uint)param_1 & 0xfff80000) == 0x8000000) {
    _DAT_40022010 = _DAT_40022010 | 1;
    *param_1 = param_2;
    if ((_DAT_4002200c & 1) == 0) {
      puVar3 = (uint *)&DAT_40022010;
      if ((int)(_DAT_4002200c << 0x1d) < 0) {
        uVar1 = 1;
      }
      else {
        uVar1 = 2;
        if (-1 < (int)(_DAT_4002200c << 0x1b)) {
          uVar1 = 3;
        }
        puVar3 = (uint *)&DAT_40022010;
      }
      goto LAB_08024b7e;
    }
    iVar4 = 0x100000;
    do {
      if ((_DAT_4002200c & 1) == 0) {
LAB_08024aea:
        if ((int)(_DAT_4002200c << 0x1d) < 0) {
          uVar1 = 1;
        }
        else {
          uVar1 = 2;
          if (-1 < (int)(_DAT_4002200c << 0x1b)) {
            uVar1 = 3;
          }
        }
        if (iVar4 != 1) {
          puVar3 = (uint *)&DAT_40022010;
          goto LAB_08024b7e;
        }
        break;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -1;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -2;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -3;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -4;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -5;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -6;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -7;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -8;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -9;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -10;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -0xb;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -0xc;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -0xd;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -0xe;
        goto LAB_08024aea;
      }
      if ((_DAT_4002200c & 1) == 0) {
        iVar4 = iVar4 + -0xf;
        goto LAB_08024aea;
      }
      iVar4 = iVar4 + -0x10;
    } while (iVar4 != 0);
    puVar3 = (uint *)&DAT_40022010;
  }
  else {
    if (param_1 < (undefined2 *)0x8400000) {
      return 3;
    }
    _DAT_40022090 = _DAT_40022090 | 1;
    *param_1 = param_2;
    if ((_DAT_4002208c & 1) == 0) {
      puVar3 = (uint *)&DAT_40022090;
      if ((int)(_DAT_4002208c << 0x1d) < 0) {
        uVar1 = 1;
        goto LAB_08024b7e;
      }
      uVar2 = _DAT_4002208c;
      goto LAB_08024898;
    }
    iVar4 = 0x100000;
    do {
      if ((_DAT_4002208c & 1) == 0) {
LAB_08024b52:
        if ((int)(_DAT_4002208c << 0x1d) < 0) {
          uVar1 = 1;
        }
        else {
          uVar1 = 2;
          if (-1 < (int)(_DAT_4002208c << 0x1b)) {
            uVar1 = 3;
          }
        }
        if (iVar4 != 1) {
          puVar3 = (uint *)&DAT_40022090;
          goto LAB_08024b7e;
        }
        break;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -1;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -2;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -3;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -4;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -5;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -6;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -7;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -8;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -9;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -10;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -0xb;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -0xc;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -0xd;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -0xe;
        goto LAB_08024b52;
      }
      if ((_DAT_4002208c & 1) == 0) {
        iVar4 = iVar4 + -0xf;
        goto LAB_08024b52;
      }
      iVar4 = iVar4 + -0x10;
    } while (iVar4 != 0);
    puVar3 = (uint *)&DAT_40022090;
  }
  uVar1 = 4;
LAB_08024b7e:
  *puVar3 = *puVar3 & 0xfffffffe;
  return uVar1;
}

 (GhidraScript)  
INFO  REPORT: Save succeeded for processed file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
