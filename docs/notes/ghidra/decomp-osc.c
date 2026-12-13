openjdk version "25.0.5.1" 2026-11-17
OpenJDK Runtime Environment (nix) (build 25.0.5.1+2)
OpenJDK 64-Bit Server VM (nix) (build 25.0.5.1+2, mixed mode)
INFO  Using log config file: jar:file:/nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Framework/Generic/lib/Generic.jar!/generic.log4j.xml (LoggingInitialization)  
INFO  Using log file: /home/normal/.config/ghidra/ghidra_12.2_NIX/application.log (LoggingInitialization)  
INFO  Loading user preferences: /home/normal/.config/ghidra/ghidra_12.2_NIX/preferences (Preferences)  
INFO  Searching for classes... (ClassSearcher)  
INFO  Class search complete (879 ms) (ClassSearcher)  
INFO  Initializing SSL Context (DefaultSSLContextInitializer)  
INFO  Initializing Random Number Generator... (SecureRandomFactory)  
INFO  Random Number Generator initialization complete: NativePRNGNonBlocking (SecureRandomFactory)  
ERROR No readable OS CA certificate bundle found among known Linux/BSD locations.
The process may lack read permission, the ca-certificates package may not
be installed (common in minimal container images), or this OS distro's layout
isn't currently supported.
 (UnixSystemTrustKeyStoreUtil)  
INFO  Loaded 118 trusted CA certificates from the Java default trust store. (DefaultTrustManagerFactory)  
INFO  Headless startup complete (1727 ms) (AnalyzeHeadless)  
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
INFO  REPORT: Execute script: DecompileAt.java '0x0802dce0' '0x08015b64' '0x0801a95c' '0x0801ad00' '0x0801b80c' '0x0801b8dc' '0x08009408' '0x08009360'  (HeadlessAnalyzer)  
INFO  SCRIPT: /home/normal/Code/DSO510/ghidra-scripts/DecompileAt.java (HeadlessAnalyzer)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== task_osc @ 0802dce0 size=4594 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void task_osc(void)

{
  byte *pbVar1;
  byte bVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  int iVar12;
  int iVar13;
  int iVar14;
  int iVar15;
  int iVar16;
  int iVar17;
  int iVar18;
  int iVar19;
  int iVar20;
  int iVar21;
  int iVar22;
  int iVar23;
  int iVar24;
  int iVar25;
  int iVar26;
  int iVar27;
  int iVar28;
  int iVar29;
  int iVar30;
  int iVar31;
  int iVar32;
  int iVar33;
  int iVar34;
  int iVar35;
  int iVar36;
  int iVar37;
  int iVar38;
  int iVar39;
  int iVar40;
  int iVar41;
  int iVar42;
  int iVar43;
  float fVar44;
  float fVar45;
  float fVar46;
  float fVar47;
  undefined8 uVar48;
  undefined8 uVar49;
  undefined8 uVar50;
  float fVar51;
  int iVar52;
  uint uVar53;
  uint uVar54;
  ushort *puVar55;
  int iVar56;
  undefined1 *puVar57;
  char cVar58;
  byte bVar59;
  uint uVar60;
  ushort *puVar61;
  undefined4 uVar62;
  undefined4 uVar64;
  undefined4 uVar63;
  uint uVar65;
  uint uVar66;
  uint uVar67;
  uint in_fpscr;
  short sVar68;
  float fVar69;
  float fVar70;
  float fVar71;
  float fVar72;
  float fVar73;
  float fVar74;
  float fVar75;
  float fVar76;
  undefined4 uVar77;
  undefined4 uVar78;
  undefined8 uVar79;
  undefined1 uStack_6;
  undefined1 uStack_5;
  undefined1 uStack_4;
  undefined1 uStack_3;
  undefined1 uStack_2;
  undefined1 uStack_1;
  
  fVar51 = DAT_0802e080;
  uVar50 = DAT_0802e078;
  uVar49 = DAT_0802e070;
  uVar48 = DAT_0802e068;
  fVar47 = DAT_0802e064;
  fVar46 = DAT_0802e060;
  fVar45 = DAT_0802e05c;
  fVar44 = DAT_0802e058;
  do {
    do {
      do {
        iVar52 = FUN_08030654(_sem_display,0xffffffff);
      } while (iVar52 != 1);
    } while (DAT_200003bc != '\x02');
    if (DAT_200000ec == '\x02') {
      if ((DAT_200000f5 == '\0') || (DAT_200000f4 < 4)) {
        if (DAT_20000284 == 2) {
          DAT_20000284 = 1;
          if (DAT_200000f4 < 4) {
            _DAT_20000290 = (short)(_DAT_4002005c << 2);
          }
          else {
            _DAT_20000290 = (short)_DAT_40020084;
          }
          _DAT_20000290 = 0x7594 - _DAT_20000290;
          DAT_20000292 = DAT_200000f4;
          _DAT_20000293 = _DAT_200000e9;
          uStack_5 = 2;
          _DAT_2000028e = 0;
          xQueueGenericSend(_queue_display_events,&uStack_5,0xffffffff);
          _DAT_40020080 = 0;
          _DAT_40020084 = 0;
          _DAT_40020088 = 0;
          _DAT_4002008c = 0;
          _DAT_40020408 = 0;
          _DAT_4002040c = 0;
          _DAT_40020410 = 0;
          _DAT_40020414 = 0;
          _DAT_4002041c = 0;
          _DAT_40020420 = 0;
          _DAT_40020424 = 0;
          _DAT_40020428 = 0;
          _DAT_40020404 = _DAT_40020404 | 0xff;
          _DAT_40020030 = 0;
          _DAT_40020034 = 0;
          _DAT_40020038 = 0;
          _DAT_4002003c = 0;
          _DAT_40020058 = 0;
          _DAT_4002005c = 0;
          _DAT_40020060 = 0;
          _DAT_40020064 = 0;
          _DAT_40020004 = _DAT_40020004 | 0xf0f0f00;
          _DAT_4002100c = _DAT_4002100c & 0xffffd7ff;
          _DAT_40021010 = _DAT_40021010 & 0xffffffb1;
        }
        if (DAT_20000284 == 1) {
          sVar68 = _DAT_20000290;
LAB_0802e04c:
          FUN_08015d08(sVar68,_DAT_2000028e >> 0xf);
          DAT_20000284 = 0;
        }
      }
      else {
        uVar53 = 0;
        if ((_DAT_40020084 & 0xffff) != 0x7594) {
          uVar53 = 0x7593 - _DAT_40020084;
        }
        uVar60 = uVar53 & 0xffff;
        if (DAT_20000284 == 5) {
          if (DAT_200000ed == '\0') {
            if ((int)(uint)_DAT_20000280[uVar60] < _DAT_200000f0 + 0x80) goto LAB_0802e442;
          }
          else if (_DAT_200000f0 + 0x80 < (int)(uint)_DAT_20000280[uVar60]) {
LAB_0802e442:
            DAT_20000284 = 4;
          }
        }
        else if (DAT_20000284 == 4) {
          if (DAT_200000ed == '\0') {
            if (_DAT_200000f0 + 0x80 <= (int)(uint)_DAT_20000280[uVar60]) goto LAB_0802e3e6;
          }
          else if ((int)(uint)_DAT_20000280[uVar60] <= _DAT_200000f0 + 0x80) {
LAB_0802e3e6:
            DAT_20000284 = 3;
            if ((_DAT_20000286 == 0) && (uVar60 < _DAT_20000296)) {
              _DAT_20000296 = _DAT_20000296 - (short)uVar53;
              _DAT_4000182c = 0x7594 - (uint)_DAT_20000296;
              _DAT_40001828 = 0;
              _DAT_40001814 = _DAT_40001814 | 1;
            }
            _DAT_40001800 = _DAT_40001800 | 1;
            DAT_200000f5 = '\0';
          }
        }
        else {
          if ((DAT_20000284 != 0) || ((uVar53 & 0xffff) == 0)) goto LAB_0802ee64;
          if (DAT_200000ed == '\0') {
            if ((int)(uint)*_DAT_20000280 < _DAT_200000f0 + 0x80) goto LAB_0802e442;
          }
          else if (_DAT_200000f0 + 0x80 < (int)(uint)*_DAT_20000280) goto LAB_0802e442;
          DAT_20000284 = 5;
        }
      }
      goto LAB_0802ee64;
    }
    if (0x11 < DAT_200000f4) {
      if (DAT_200000f5 == '\0') {
        if (DAT_20000284 == 1) {
          sVar68 = 0;
          goto LAB_0802e04c;
        }
      }
      else {
        FUN_08018310();
        FUN_08018678();
      }
      goto LAB_0802ee64;
    }
    if (DAT_20000284 != 1) {
      if ((5 < DAT_20000284) && (DAT_20000284 = 0, DAT_200000f5 != '\0')) {
        if (DAT_200000f4 < 4) {
          FUN_0801ad00();
        }
        else {
          FUN_0801a95c();
        }
      }
      goto LAB_0802ee64;
    }
    if (DAT_2000028c == '\0') {
      FUN_08015d08(0,_DAT_2000028e >> 0xf);
    }
    if (DAT_200000f5 == '\0') {
      if (-1 < (short)_DAT_2000028e) {
        _DAT_2000028e = _DAT_2000028e | 0x8000;
      }
    }
    else {
      _DAT_2000028e = _DAT_2000028e & 0x7fff;
    }
    _DAT_40020080 = 0;
    _DAT_40020084 = 0;
    _DAT_40020088 = 0;
    _DAT_4002008c = 0;
    _DAT_40020408 = 0;
    _DAT_4002040c = 0;
    _DAT_40020410 = 0;
    _DAT_40020414 = 0;
    _DAT_4002041c = 0;
    _DAT_40020420 = 0;
    _DAT_40020424 = 0;
    _DAT_40020428 = 0;
    _DAT_40020404 = _DAT_40020404 | 0xff;
    _DAT_40020030 = 0;
    _DAT_40020034 = 0;
    _DAT_40020038 = 0;
    _DAT_4002003c = 0;
    _DAT_40020058 = 0;
    _DAT_4002005c = 0;
    _DAT_40020060 = 0;
    _DAT_40020064 = 0;
    _DAT_40020004 = _DAT_40020004 | 0xf0f0f00;
    _DAT_4002100c = _DAT_4002100c & 0xffffd7ff;
    _DAT_40021010 = _DAT_40021010 & 0xffffffb1;
    DAT_20000284 = 2;
    FUN_08018310();
    FUN_08018678();
    if (DAT_200000f6 == 0) goto switchD_0802e378_default;
    if (DAT_200000f6 == 1) {
      if (99 < DAT_200000f9) {
        DAT_200000f9 = 0;
        if ((_DAT_2000010c == 0) && (DAT_200000e9 < 9)) {
          cVar58 = DAT_200000e9 + 1;
          _DAT_200000e9 = CONCAT11(DAT_200000ea,cVar58);
          FUN_08008834(cVar58);
          uStack_3 = 4;
          xQueueGenericSend(_queue_display_events,&uStack_3,0xffffffff);
        }
        else {
          if (_DAT_2000010c < 5000000) {
            if (_DAT_2000010c < 3000000) {
              if (_DAT_2000010c < 1000000) {
                if (_DAT_2000010c < 500000) {
                  if (_DAT_2000010c < 300000) {
                    if (_DAT_2000010c < 100000) {
                      if (_DAT_2000010c < 50000) {
                        if (_DAT_2000010c < 30000) {
                          if (_DAT_2000010c < 10000) {
                            if (_DAT_2000010c < 5000) {
                              if (_DAT_2000010c < 3000) {
                                if (_DAT_2000010c < 1000) {
                                  if (_DAT_2000010c < 500) {
                                    if (_DAT_2000010c < 300) {
                                      if (_DAT_2000010c < 100) {
                                        if (_DAT_2000010c < 0x32) {
                                          DAT_200000f4 = 0x11;
                                          if (0x1d < _DAT_2000010c) {
                                            DAT_200000f4 = 0x10;
                                          }
                                        }
                                        else {
                                          DAT_200000f4 = 0xf;
                                        }
                                      }
                                      else {
                                        DAT_200000f4 = 0xe;
                                      }
                                    }
                                    else {
                                      DAT_200000f4 = 0xd;
                                    }
                                  }
                                  else {
                                    DAT_200000f4 = 0xc;
                                  }
                                }
                                else {
                                  DAT_200000f4 = 0xb;
                                }
                              }
                              else {
                                DAT_200000f4 = 10;
                              }
                            }
                            else {
                              DAT_200000f4 = 9;
                            }
                          }
                          else {
                            DAT_200000f4 = 8;
                          }
                        }
                        else {
                          DAT_200000f4 = 7;
                        }
                      }
                      else {
                        DAT_200000f4 = 6;
                      }
                    }
                    else {
                      DAT_200000f4 = 5;
                    }
                  }
                  else {
                    DAT_200000f4 = 4;
                  }
                }
                else {
                  DAT_200000f4 = 3;
                }
              }
              else {
                DAT_200000f4 = 2;
              }
            }
            else {
              DAT_200000f4 = 1;
            }
          }
          else {
            DAT_200000f4 = 0;
          }
          uStack_4 = 2;
          xQueueGenericSend(_queue_display_events,&uStack_4,0xffffffff);
          DAT_200000f6 = 0xf1;
          FUN_08008834(DAT_200000e9);
          FUN_08015b64();
        }
      }
      goto switchD_0802e378_default;
    }
    if (DAT_200000f9 < 0x28) goto switchD_0802e378_default;
    iVar52 = 0;
    DAT_200000f9 = 0;
    uVar53 = (uint)*_DAT_2000027c;
    uVar60 = uVar53;
    do {
      uVar66 = (uint)_DAT_2000027c[iVar52 + 1];
      uVar54 = (uint)_DAT_2000027c[iVar52 + 2];
      uVar65 = (uint)_DAT_2000027c[iVar52 + 3];
      uVar67 = (uint)_DAT_2000027c[iVar52 + 4];
      if (uVar60 < uVar66) {
        uVar60 = uVar66;
      }
      if (uVar66 < uVar53) {
        uVar53 = uVar66;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
      if (uVar60 < uVar65) {
        uVar60 = uVar65;
      }
      if (uVar65 < uVar53) {
        uVar53 = uVar65;
      }
      if (uVar60 < uVar67) {
        uVar60 = uVar67;
      }
      uVar54 = (uint)_DAT_2000027c[iVar52 + 5];
      if (uVar67 < uVar53) {
        uVar53 = uVar67;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      uVar65 = (uint)_DAT_2000027c[iVar52 + 6];
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
      if (uVar60 < uVar65) {
        uVar60 = uVar65;
      }
      uVar54 = (uint)_DAT_2000027c[iVar52 + 7];
      if (uVar65 < uVar53) {
        uVar53 = uVar65;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      uVar65 = (uint)_DAT_2000027c[iVar52 + 8];
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
      if (uVar60 < uVar65) {
        uVar60 = uVar65;
      }
      uVar54 = (uint)_DAT_2000027c[iVar52 + 9];
      if (uVar65 < uVar53) {
        uVar53 = uVar65;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      uVar65 = (uint)_DAT_2000027c[iVar52 + 10];
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
      if (uVar60 < uVar65) {
        uVar60 = uVar65;
      }
      uVar54 = (uint)_DAT_2000027c[iVar52 + 0xb];
      if (uVar65 < uVar53) {
        uVar53 = uVar65;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      uVar65 = (uint)_DAT_2000027c[iVar52 + 0xc];
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
      if (uVar60 < uVar65) {
        uVar60 = uVar65;
      }
      uVar54 = (uint)_DAT_2000027c[iVar52 + 0xd];
      if (uVar65 < uVar53) {
        uVar53 = uVar65;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      uVar65 = (uint)_DAT_2000027c[iVar52 + 0xe];
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
      if (uVar60 < uVar65) {
        uVar60 = uVar65;
      }
      uVar54 = (uint)_DAT_2000027c[iVar52 + 0xf];
      if (uVar65 < uVar53) {
        uVar53 = uVar65;
      }
      if (uVar60 < uVar54) {
        uVar60 = uVar54;
      }
      iVar52 = iVar52 + 0xf;
      if (uVar54 < uVar53) {
        uVar53 = uVar54;
      }
    } while (iVar52 != 300);
    switch(DAT_200000f6 & 0xf) {
    case 1:
      if (uVar53 < 0x26 || 0xda < uVar60) {
LAB_0802e4f6:
        if (DAT_200000e9 < 9) {
          cVar58 = DAT_200000e9 + 1;
          _DAT_200000e9 = CONCAT11(DAT_200000ea,cVar58);
          FUN_08008834(cVar58);
          uStack_2 = 4;
          goto LAB_0802e6f4;
        }
      }
      goto LAB_0802e518;
    case 2:
      if (DAT_200000f8 == '\0') goto LAB_0802e62e;
      DAT_200000e8 = 1;
      _DAT_40011010 = 0x20;
      uStack_2 = 4;
      xQueueGenericSend(_queue_display_events,&uStack_2,0xffffffff);
      DAT_200000f6 = DAT_200000f6 + 1;
      break;
    case 3:
      if (uVar60 == 0xe4) {
        iVar52 = ((int)DAT_200000ea - uVar53) + 0x30;
        if (iVar52 < -100) {
          DAT_200000f6 = DAT_200000f6 + 1;
          iVar52 = 0x9c;
        }
        cVar58 = (char)iVar52;
        _DAT_200000e9 = CONCAT11(cVar58,DAT_200000e9);
      }
      else if (uVar53 == 0x1c) {
        iVar52 = ((int)DAT_200000ea - uVar60) + 0xd0;
        if (100 < iVar52) {
          DAT_200000f6 = DAT_200000f6 + 1;
          iVar52 = 100;
        }
        cVar58 = (char)iVar52;
        _DAT_200000e9 = CONCAT11(cVar58,DAT_200000e9);
      }
      else {
        iVar52 = ((int)DAT_200000ea -
                 (uVar53 + ((int)(short)((short)(uVar60 - uVar53) +
                                        (short)((uVar60 - uVar53 & 0xffff) >> 0xf)) >> 1))) + 0x80;
        if (99 < iVar52) {
          iVar52 = 100;
        }
        if (iVar52 < -99) {
          iVar52 = -100;
        }
        cVar58 = (char)iVar52;
        _DAT_200000e9 = CONCAT11(cVar58,DAT_200000e9);
        DAT_200000f6 = 0xff;
      }
      if (DAT_200000f4 < 10) {
        iVar52 = (uint)DAT_200000e9 * 2;
        if (DAT_200000f4 == 9) {
          puVar55 = (ushort *)(&DAT_20000252 + iVar52);
          puVar61 = (ushort *)(&DAT_20000216 + iVar52);
        }
        else {
          puVar55 = (ushort *)(&DAT_20000266 + iVar52);
          puVar61 = (ushort *)(&DAT_2000022a + iVar52);
        }
      }
      else {
        iVar52 = (uint)DAT_200000e9 * 2;
        puVar55 = (ushort *)(&DAT_2000023e + iVar52);
        puVar61 = (ushort *)(&DAT_20000202 + iVar52);
      }
      fVar69 = (float)VectorSignedToFloat((uint)*puVar55 - (uint)*puVar61,
                                          (byte)(in_fpscr >> 0x16) & 3);
      fVar76 = (float)VectorSignedToFloat(cVar58 + 100,(byte)(in_fpscr >> 0x16) & 3);
      uStack_2 = 5;
      fVar70 = (float)VectorUnsignedToFloat((uint)*puVar61,(byte)(in_fpscr >> 0x16) & 3);
      _DAT_40002034 = VectorFloatToUnsigned((fVar69 / fVar44) * fVar76 + fVar70,3);
LAB_0802e6f4:
      xQueueGenericSend(_queue_display_events,&uStack_2,0xffffffff);
      break;
    case 4:
      if (uVar53 == 0x1c || uVar60 == 0xe4) goto LAB_0802e4f6;
LAB_0802e518:
      DAT_200000f6 = DAT_200000f6 + 1;
      break;
    case 5:
      if ('c' < DAT_200000ea) {
        DAT_200000ea = 'd';
      }
      if (DAT_200000ea < -99) {
        DAT_200000ea = -100;
      }
      if (DAT_200000f4 < 10) {
        iVar52 = (uint)DAT_200000e9 * 2;
        if (DAT_200000f4 == 9) {
          puVar55 = (ushort *)(&DAT_20000252 + iVar52);
          puVar61 = (ushort *)(&DAT_20000216 + iVar52);
        }
        else {
          puVar55 = (ushort *)(&DAT_20000266 + iVar52);
          puVar61 = (ushort *)(&DAT_2000022a + iVar52);
        }
      }
      else {
        iVar52 = (uint)DAT_200000e9 * 2;
        puVar55 = (ushort *)(&DAT_2000023e + iVar52);
        puVar61 = (ushort *)(&DAT_20000202 + iVar52);
      }
      fVar69 = (float)VectorSignedToFloat((uint)*puVar55 - (uint)*puVar61,
                                          (byte)(in_fpscr >> 0x16) & 3);
      fVar76 = (float)VectorSignedToFloat(DAT_200000ea + 100,(byte)(in_fpscr >> 0x16) & 3);
      uStack_2 = 5;
      fVar70 = (float)VectorUnsignedToFloat((uint)*puVar61,(byte)(in_fpscr >> 0x16) & 3);
      _DAT_40002034 = VectorFloatToUnsigned((fVar69 / fVar44) * fVar76 + fVar70,3);
      xQueueGenericSend(_queue_display_events,&uStack_2,0xffffffff);
LAB_0802e62e:
      DAT_200000f6 = 0xff;
      break;
    case 6:
      break;
    case 7:
      break;
    case 8:
      break;
    case 9:
      break;
    case 10:
      break;
    case 0xb:
      break;
    case 0xc:
      break;
    case 0xd:
      break;
    case 0xe:
      break;
    case 0xf:
      if (DAT_200000f6 == 0xff) {
        _DAT_200000ee =
             CONCAT22((short)((uVar60 - uVar53) + ((uVar60 - uVar53 & 0xffff) >> 0xf) >> 1) +
                      (short)uVar53 + -0x80,_DAT_200000ee);
        uStack_2 = 6;
        DAT_200000f6 = 0;
        goto LAB_0802e6f4;
      }
    }
switchD_0802e378_default:
    bVar59 = DAT_200000f7;
    if ((0x27 < DAT_200000f9) && (uVar53 = (uint)DAT_200000f7, uVar53 != 0)) {
      DAT_200000f9 = 0;
      if (uVar53 == 1) {
        if (DAT_200000f4 < 10) {
          if (DAT_200000f4 == 9) {
            puVar55 = (ushort *)&DAT_20000252;
            puVar61 = (ushort *)&DAT_20000216;
          }
          else {
            puVar55 = (ushort *)&DAT_20000266;
            puVar61 = (ushort *)&DAT_2000022a;
          }
        }
        else {
          puVar55 = (ushort *)&DAT_2000023e;
          puVar61 = (ushort *)&DAT_20000202;
        }
        fVar69 = (float)VectorSignedToFloat((uint)*puVar55 - (uint)*puVar61,
                                            (byte)(in_fpscr >> 0x16) & 3);
        fVar76 = (float)VectorSignedToFloat(DAT_200000ea + 100,(byte)(in_fpscr >> 0x16) & 3);
        fVar70 = (float)VectorUnsignedToFloat((uint)*puVar61,(byte)(in_fpscr >> 0x16) & 3);
        _DAT_40002034 = VectorFloatToUnsigned((fVar69 / fVar44) * fVar76 + fVar70,3);
        DAT_200000f7 = 0x10;
      }
      else if (uVar53 == 0x80) {
        DAT_200000f7 = 0;
        FUN_08008834(DAT_200000e9);
        uStack_1 = 4;
        xQueueGenericSend(_queue_display_events,&uStack_1,0xffffffff);
        uVar53 = (uint)DAT_200000e9;
        _DAT_200000e9 = _DAT_200000e9 & 0xff;
        _DAT_200000ee = 0;
        if (DAT_200000f4 < 10) {
          iVar52 = uVar53 * 2;
          if (DAT_200000f4 == 9) {
            puVar55 = (ushort *)(&DAT_20000252 + iVar52);
            puVar61 = (ushort *)(&DAT_20000216 + iVar52);
          }
          else {
            puVar55 = (ushort *)(&DAT_20000266 + iVar52);
            puVar61 = (ushort *)(&DAT_2000022a + iVar52);
          }
        }
        else {
          iVar52 = uVar53 * 2;
          puVar55 = (ushort *)(&DAT_2000023e + iVar52);
          puVar61 = (ushort *)(&DAT_20000202 + iVar52);
        }
        fVar69 = (float)VectorSignedToFloat((uint)*puVar55 - (uint)*puVar61,
                                            (byte)(in_fpscr >> 0x16) & 3);
        fVar76 = (float)VectorUnsignedToFloat((uint)*puVar61,(byte)(in_fpscr >> 0x16) & 3);
        uStack_1 = 5;
        _DAT_40002034 = VectorFloatToUnsigned((fVar69 / fVar44) * fVar45 + fVar76,3);
        xQueueGenericSend(_queue_display_events,&uStack_1,0xffffffff);
        uStack_1 = 6;
        xQueueGenericSend(_queue_display_events,&uStack_1,0xffffffff);
      }
      else {
        iVar52 = 0;
        fVar69 = fVar46;
        do {
          fVar76 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52],(byte)(in_fpscr >> 0x16) & 3);
          fVar70 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52 + 1],(byte)(in_fpscr >> 0x16) & 3);
          fVar71 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52 + 2],(byte)(in_fpscr >> 0x16) & 3);
          fVar72 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52 + 3],(byte)(in_fpscr >> 0x16) & 3);
          fVar73 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52 + 4],(byte)(in_fpscr >> 0x16) & 3);
          fVar74 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52 + 5],(byte)(in_fpscr >> 0x16) & 3);
          fVar75 = (float)VectorUnsignedToFloat
                                    ((uint)_DAT_2000027c[iVar52 + 6],(byte)(in_fpscr >> 0x16) & 3);
          iVar52 = iVar52 + 7;
          fVar69 = fVar69 + fVar76 + fVar70 + fVar71 + fVar72 + fVar73 + fVar74 + fVar75;
        } while (iVar52 != 0x12d);
        iVar52 = (int)DAT_200000ea;
        uVar77 = (undefined4)uVar48;
        uVar63 = (undefined4)((ulonglong)uVar48 >> 0x20);
        uVar78 = (undefined4)uVar49;
        uVar64 = (undefined4)((ulonglong)uVar49 >> 0x20);
        if (iVar52 + 100 == 0) {
          fVar69 = fVar69 / fVar47 + -28.0;
          uVar79 = FUN_080344c0(fVar69);
          uVar62 = (undefined4)((ulonglong)uVar79 >> 0x20);
          iVar56 = FUN_08034540((int)uVar79,uVar62,uVar77,uVar63);
          if ((iVar56 != 0) ||
             (iVar56 = FUN_08034540((int)uVar79,uVar62,uVar78,uVar64), iVar56 == 0)) {
            uVar60 = in_fpscr & 0xfffffff;
            uVar54 = uVar60 | (uint)(fVar69 < 0.0) << 0x1f | (uint)(fVar69 == 0.0) << 0x1e;
            in_fpscr = uVar54 | (uint)NAN(fVar69) << 0x1c;
            bVar2 = (byte)(uVar54 >> 0x18);
            if (((bool)(bVar2 >> 6 & 1) || bVar2 >> 7 != ((byte)(in_fpscr >> 0x1c) & 1)) ||
               (uVar60 = uVar60 | (uint)(fVar69 < 1.0) << 0x1f,
               in_fpscr = uVar60 | (uint)NAN(fVar69) << 0x1c,
               (byte)(uVar60 >> 0x1f) == ((byte)(in_fpscr >> 0x1c) & 1))) {
              uVar60 = in_fpscr & 0xfffffff;
              uVar54 = uVar60 | (uint)(fVar69 < 0.0) << 0x1f;
              in_fpscr = uVar54 | (uint)NAN(fVar69) << 0x1c;
              if (((byte)(uVar54 >> 0x1f) == ((byte)(in_fpscr >> 0x1c) & 1)) ||
                 (uVar60 = uVar60 | (uint)(fVar69 < -1.0) << 0x1f | (uint)(fVar69 == -1.0) << 0x1e,
                 in_fpscr = uVar60 | (uint)NAN(fVar69) << 0x1c, bVar2 = (byte)(uVar60 >> 0x18),
                 (bool)(bVar2 >> 6 & 1) || bVar2 >> 7 != ((byte)(in_fpscr >> 0x1c) & 1))) {
                uVar60 = in_fpscr & 0xfffffff;
                uVar54 = uVar60 | (uint)(fVar69 < 1.5) << 0x1f | (uint)(fVar69 == 1.5) << 0x1e;
                in_fpscr = uVar54 | (uint)NAN(fVar69) << 0x1c;
                bVar2 = (byte)(uVar54 >> 0x18);
                if ((!((bool)(bVar2 >> 6 & 1) || bVar2 >> 7 != ((byte)(in_fpscr >> 0x1c) & 1))) ||
                   (uVar60 = uVar60 | (uint)(fVar69 < -1.5) << 0x1f,
                   in_fpscr = uVar60 | (uint)NAN(fVar69) << 0x1c,
                   (byte)(uVar60 >> 0x1f) != ((byte)(in_fpscr >> 0x1c) & 1))) {
                  puVar57 = &DAT_200000e8 + (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
                  fVar76 = (float)VectorUnsignedToFloat
                                            ((uint)*(ushort *)(puVar57 + 0x106),
                                             (byte)(in_fpscr >> 0x16) & 3);
                  fVar76 = fVar76 + fVar69 * -5.0;
                }
                else {
                  puVar57 = &DAT_200000e8 + (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
                  fVar76 = (float)VectorUnsignedToFloat
                                            ((uint)*(ushort *)(puVar57 + 0x106),
                                             (byte)(in_fpscr >> 0x16) & 3);
                  fVar76 = fVar76 - fVar69;
                }
                *(short *)(puVar57 + 0x106) = (short)(int)fVar76;
              }
              else {
                iVar56 = (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
                *(short *)(&DAT_200000e8 + iVar56 + 0x106) =
                     *(short *)(&DAT_200000e8 + iVar56 + 0x106) + 1;
              }
            }
            else {
              iVar56 = (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
              *(short *)(&DAT_200000e8 + iVar56 + 0x106) =
                   *(short *)(&DAT_200000e8 + iVar56 + 0x106) + -1;
            }
          }
        }
        else {
          fVar69 = fVar69 / fVar47 + fVar51;
          uVar79 = FUN_080344c0(fVar69);
          uVar62 = (undefined4)((ulonglong)uVar79 >> 0x20);
          iVar56 = FUN_08034540((int)uVar79,uVar62,uVar77,uVar63);
          if ((iVar56 != 0) ||
             (iVar56 = FUN_08034540((int)uVar79,uVar62,uVar78,uVar64), iVar56 == 0)) {
            uVar60 = in_fpscr & 0xfffffff;
            uVar54 = uVar60 | (uint)(fVar69 < 0.0) << 0x1f | (uint)(fVar69 == 0.0) << 0x1e;
            in_fpscr = uVar54 | (uint)NAN(fVar69) << 0x1c;
            bVar2 = (byte)(uVar54 >> 0x18);
            if (((bool)(bVar2 >> 6 & 1) || bVar2 >> 7 != ((byte)(in_fpscr >> 0x1c) & 1)) ||
               (uVar60 = uVar60 | (uint)(fVar69 < 1.0) << 0x1f,
               in_fpscr = uVar60 | (uint)NAN(fVar69) << 0x1c,
               (byte)(uVar60 >> 0x1f) == ((byte)(in_fpscr >> 0x1c) & 1))) {
              uVar60 = in_fpscr & 0xfffffff;
              uVar54 = uVar60 | (uint)(fVar69 < 0.0) << 0x1f;
              in_fpscr = uVar54 | (uint)NAN(fVar69) << 0x1c;
              if (((byte)(uVar54 >> 0x1f) == ((byte)(in_fpscr >> 0x1c) & 1)) ||
                 (uVar60 = uVar60 | (uint)(fVar69 < -1.0) << 0x1f | (uint)(fVar69 == -1.0) << 0x1e,
                 in_fpscr = uVar60 | (uint)NAN(fVar69) << 0x1c, bVar2 = (byte)(uVar60 >> 0x18),
                 (bool)(bVar2 >> 6 & 1) || bVar2 >> 7 != ((byte)(in_fpscr >> 0x1c) & 1))) {
                uVar60 = in_fpscr & 0xfffffff;
                uVar54 = uVar60 | (uint)(fVar69 < 1.5) << 0x1f | (uint)(fVar69 == 1.5) << 0x1e;
                in_fpscr = uVar54 | (uint)NAN(fVar69) << 0x1c;
                bVar2 = (byte)(uVar54 >> 0x18);
                if ((!((bool)(bVar2 >> 6 & 1) || bVar2 >> 7 != ((byte)(in_fpscr >> 0x1c) & 1))) ||
                   (uVar60 = uVar60 | (uint)(fVar69 < -1.5) << 0x1f,
                   in_fpscr = uVar60 | (uint)NAN(fVar69) << 0x1c,
                   (byte)(uVar60 >> 0x1f) != ((byte)(in_fpscr >> 0x1c) & 1))) {
                  puVar57 = &DAT_200000e8 + (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
                  fVar76 = (float)VectorUnsignedToFloat
                                            ((uint)*(ushort *)(puVar57 + 0x142),
                                             (byte)(in_fpscr >> 0x16) & 3);
                  fVar76 = fVar76 + fVar69 * -5.0;
                }
                else {
                  puVar57 = &DAT_200000e8 + (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
                  fVar76 = (float)VectorUnsignedToFloat
                                            ((uint)*(ushort *)(puVar57 + 0x142),
                                             (byte)(in_fpscr >> 0x16) & 3);
                  fVar76 = fVar76 - fVar69;
                }
                sVar68 = (short)(int)fVar76;
              }
              else {
                puVar57 = &DAT_200000e8 + (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
                sVar68 = *(short *)(puVar57 + 0x142) + 1;
              }
              *(short *)(puVar57 + 0x142) = sVar68;
            }
            else {
              iVar56 = (uVar53 & 0xf) * 2 + (uint)(bVar59 >> 4) * 0x14;
              *(short *)(&DAT_200000e8 + iVar56 + 0x142) =
                   *(short *)(&DAT_200000e8 + iVar56 + 0x142) + -1;
            }
          }
        }
        if (DAT_200000f4 < 10) {
          iVar56 = (uVar53 & 0xf) * 2;
          if (DAT_200000f4 == 9) {
            puVar55 = (ushort *)(&DAT_20000252 + iVar56);
            puVar61 = (ushort *)(&DAT_20000216 + iVar56);
          }
          else {
            puVar55 = (ushort *)(&DAT_20000266 + iVar56);
            puVar61 = (ushort *)(&DAT_2000022a + iVar56);
          }
        }
        else {
          iVar56 = (uVar53 & 0xf) * 2;
          puVar55 = (ushort *)(&DAT_2000023e + iVar56);
          puVar61 = (ushort *)(&DAT_20000202 + iVar56);
        }
        fVar76 = (float)VectorSignedToFloat((uint)*puVar55 - (uint)*puVar61,
                                            (byte)(in_fpscr >> 0x16) & 3);
        fVar70 = (float)VectorSignedToFloat(iVar52 + 100,(byte)(in_fpscr >> 0x16) & 3);
        fVar71 = (float)VectorUnsignedToFloat((uint)*puVar61,(byte)(in_fpscr >> 0x16) & 3);
        _DAT_40002034 = VectorFloatToUnsigned((fVar76 / fVar44) * fVar70 + fVar71,3);
        iVar52 = FUN_0803455c((int)uVar79,(int)((ulonglong)uVar79 >> 0x20),(int)uVar50,
                              (int)((ulonglong)uVar50 >> 0x20));
        if ((iVar52 == 0) &&
           (uVar53 = in_fpscr & 0xfffffff | (uint)(fVar69 < 0.5) << 0x1f,
           in_fpscr = uVar53 | (uint)NAN(fVar69) << 0x1c,
           (byte)(uVar53 >> 0x1f) != ((byte)(in_fpscr >> 0x1c) & 1))) {
          bVar59 = DAT_200000f7 + 1;
          if ((bVar59 & 0xf) == 10) {
            if (DAT_200000ea == -100) {
              _DAT_200000e9 = CONCAT11(100,DAT_200000e9);
              if (DAT_200000f4 < 10) {
                if (DAT_200000f4 == 9) {
                  puVar55 = (ushort *)&DAT_20000252;
                  puVar61 = (ushort *)&DAT_20000216;
                }
                else {
                  puVar55 = (ushort *)&DAT_20000266;
                  puVar61 = (ushort *)&DAT_2000022a;
                }
              }
              else {
                puVar55 = (ushort *)&DAT_2000023e;
                puVar61 = (ushort *)&DAT_20000202;
              }
              fVar69 = (float)VectorSignedToFloat((uint)*puVar55 - (uint)*puVar61,
                                                  (byte)(in_fpscr >> 0x16) & 3);
              fVar76 = (float)VectorUnsignedToFloat((uint)*puVar61,(byte)(in_fpscr >> 0x16) & 3);
              _DAT_40002034 = VectorFloatToUnsigned((fVar69 / fVar44) * fVar44 + fVar76,3);
              bVar59 = bVar59 & 0xf0;
            }
            else if ((bVar59 & 0xf0) == 0x30) {
              DAT_200000f7 = 0x80;
              bVar59 = DAT_200000f7;
            }
            else {
              DAT_200000f7 = DAT_200000f7 + 0x11 & 0x30;
              DAT_200000f4 = 9;
              if (DAT_200000f7 == 0x30) {
                DAT_200000f4 = 8;
              }
              _DAT_200000e9 = CONCAT11(0x9c,DAT_200000e9);
              puVar55 = (ushort *)&DAT_20000216;
              if (DAT_200000f7 == 0x30) {
                puVar55 = (ushort *)&DAT_2000022a;
              }
              _DAT_40002034 = (uint)*puVar55;
              FUN_08015b64();
              uStack_1 = 2;
              xQueueGenericSend(_queue_display_events,&uStack_1,0xffffffff);
              bVar59 = DAT_200000f7;
            }
          }
          DAT_200000f7 = bVar59;
          FUN_08008834(DAT_200000f7 & 0xf);
        }
      }
    }
    if ((DAT_200000f9 == 0xff) && (DAT_200000fa != '\0')) {
      iVar52 = 0;
      uVar53 = 0;
      DAT_200000f9 = 0;
      do {
        pbVar1 = _DAT_2000027c + iVar52;
        iVar56 = iVar52 + 1;
        iVar3 = iVar52 + 2;
        iVar4 = iVar52 + 3;
        iVar5 = iVar52 + 4;
        iVar6 = iVar52 + 5;
        iVar7 = iVar52 + 6;
        iVar8 = iVar52 + 7;
        iVar9 = iVar52 + 8;
        iVar10 = iVar52 + 9;
        iVar11 = iVar52 + 10;
        iVar12 = iVar52 + 0xb;
        iVar13 = iVar52 + 0xc;
        iVar14 = iVar52 + 0xd;
        iVar15 = iVar52 + 0xe;
        iVar16 = iVar52 + 0xf;
        iVar17 = iVar52 + 0x10;
        iVar18 = iVar52 + 0x11;
        iVar19 = iVar52 + 0x12;
        iVar20 = iVar52 + 0x13;
        iVar21 = iVar52 + 0x14;
        iVar22 = iVar52 + 0x15;
        iVar23 = iVar52 + 0x16;
        iVar24 = iVar52 + 0x17;
        iVar25 = iVar52 + 0x18;
        iVar26 = iVar52 + 0x19;
        iVar27 = iVar52 + 0x1a;
        iVar28 = iVar52 + 0x1b;
        iVar29 = iVar52 + 0x1c;
        iVar30 = iVar52 + 0x1d;
        iVar31 = iVar52 + 0x1e;
        iVar32 = iVar52 + 0x1f;
        iVar33 = iVar52 + 0x20;
        iVar34 = iVar52 + 0x21;
        iVar35 = iVar52 + 0x22;
        iVar36 = iVar52 + 0x23;
        iVar37 = iVar52 + 0x24;
        iVar38 = iVar52 + 0x25;
        iVar39 = iVar52 + 0x26;
        iVar40 = iVar52 + 0x27;
        iVar41 = iVar52 + 0x28;
        iVar42 = iVar52 + 0x29;
        iVar43 = iVar52 + 0x2a;
        iVar52 = iVar52 + 0x2b;
        uVar53 = uVar53 + *pbVar1 + (uint)_DAT_2000027c[iVar56] + (uint)_DAT_2000027c[iVar3] +
                 (uint)_DAT_2000027c[iVar4] + (uint)_DAT_2000027c[iVar5] +
                 (uint)_DAT_2000027c[iVar6] + (uint)_DAT_2000027c[iVar7] +
                 (uint)_DAT_2000027c[iVar8] + (uint)_DAT_2000027c[iVar9] +
                 (uint)_DAT_2000027c[iVar10] + (uint)_DAT_2000027c[iVar11] +
                 (uint)_DAT_2000027c[iVar12] + (uint)_DAT_2000027c[iVar13] +
                 (uint)_DAT_2000027c[iVar14] + (uint)_DAT_2000027c[iVar15] +
                 (uint)_DAT_2000027c[iVar16] + (uint)_DAT_2000027c[iVar17] +
                 (uint)_DAT_2000027c[iVar18] + (uint)_DAT_2000027c[iVar19] +
                 (uint)_DAT_2000027c[iVar20] + (uint)_DAT_2000027c[iVar21] +
                 (uint)_DAT_2000027c[iVar22] + (uint)_DAT_2000027c[iVar23] +
                 (uint)_DAT_2000027c[iVar24] + (uint)_DAT_2000027c[iVar25] +
                 (uint)_DAT_2000027c[iVar26] + (uint)_DAT_2000027c[iVar27] +
                 (uint)_DAT_2000027c[iVar28] + (uint)_DAT_2000027c[iVar29] +
                 (uint)_DAT_2000027c[iVar30] + (uint)_DAT_2000027c[iVar31] +
                 (uint)_DAT_2000027c[iVar32] + (uint)_DAT_2000027c[iVar33] +
                 (uint)_DAT_2000027c[iVar34] + (uint)_DAT_2000027c[iVar35] +
                 (uint)_DAT_2000027c[iVar36] + (uint)_DAT_2000027c[iVar37] +
                 (uint)_DAT_2000027c[iVar38] + (uint)_DAT_2000027c[iVar39] +
                 (uint)_DAT_2000027c[iVar40] + (uint)_DAT_2000027c[iVar41] +
                 (uint)_DAT_2000027c[iVar42] + (uint)_DAT_2000027c[iVar43];
      } while (iVar52 != 0x12d);
      DAT_2000027a = (undefined1)(uVar53 / 0x12d);
      DAT_200000fa = '\0';
    }
LAB_0802ee64:
    if (DAT_200003bc == '\x02') {
      if ((DAT_200000ec == '\x02') && (DAT_200000f5 != '\0')) {
        xQueueGenericSend(_sem_display,0,0);
      }
      else {
        uStack_6 = 3;
        xQueueGenericSend(_queue_display_events,&uStack_6,0xffffffff);
      }
    }
  } while( true );
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08015b64 @ 08015b64 size=416 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08015b64(void)

{
  if (DAT_200000f5 == '\0') {
    if (DAT_20000284 == '\0') {
      DAT_20000284 = '\x01';
    }
    return;
  }
  _DAT_20000293 = _DAT_200000e9;
  DAT_20000292 = DAT_200000f4;
  _DAT_40020080 = 0;
  _DAT_40020084 = 0;
  _DAT_40020088 = 0;
  _DAT_4002008c = 0;
  _DAT_40020408 = 0;
  _DAT_4002040c = 0;
  _DAT_40020410 = 0;
  _DAT_40020414 = 0;
  _DAT_4002041c = 0;
  _DAT_40020420 = 0;
  _DAT_40020424 = 0;
  _DAT_40020428 = 0;
  _DAT_40020404 = _DAT_40020404 | 0xff;
  _DAT_40020030 = 0;
  _DAT_40020034 = 0;
  _DAT_40020038 = 0;
  _DAT_4002003c = 0;
  _DAT_40020058 = 0;
  _DAT_4002005c = 0;
  _DAT_40020060 = 0;
  _DAT_40020064 = 0;
  _DAT_40020004 = _DAT_40020004 | 0xf0f0f00;
  _DAT_4002100c = _DAT_4002100c & 0xffffd7ff;
  _DAT_40021010 = _DAT_40021010 & 0xffffffb1;
  if (DAT_200000f4 < 0x12) {
    if (DAT_200000ec != '\x02') {
      DAT_20000284 = 2;
      _DAT_20000286 = 0;
      _DAT_20000288 = 0x12d;
      DAT_20000292 = DAT_200000f4;
      _DAT_20000293 = _DAT_200000e9;
      _DAT_40020030 = 0;
      _DAT_40020034 = 0;
      _DAT_40020038 = 0;
      _DAT_4002003c = 0;
      _DAT_40020058 = 0;
      _DAT_4002005c = 0;
      _DAT_40020060 = 0;
      _DAT_40020064 = 0;
      _DAT_40020080 = 0;
      _DAT_40020084 = 0;
      _DAT_40020088 = 0;
      _DAT_4002008c = 0;
      _DAT_40020408 = 0;
      _DAT_4002040c = 0;
      _DAT_40020410 = 0;
      _DAT_40020414 = 0;
      _DAT_4002041c = 0;
      _DAT_40020420 = 0;
      _DAT_40020424 = 0;
      _DAT_40020428 = 0;
      return;
    }
    DAT_20000284 = 0;
    if (DAT_200000f4 < 4) {
      FUN_0801ad00();
      goto LAB_08015ca0;
    }
  }
  DAT_20000284 = 0;
  FUN_0801a95c();
LAB_08015ca0:
  if (DAT_200000ec == '\x02') {
    _DAT_20000286 = 0x12d;
    _DAT_20000288 = 0;
    return;
  }
  _DAT_20000286 = 0;
  if (DAT_200000f4 < 0x12) {
    _DAT_20000286 = 0;
    _DAT_20000288 = 0x12d;
    return;
  }
  _DAT_20000288 = 0;
  _DAT_2000028a = 0x12d;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_0801a95c @ 0801a95c size=912 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0801a95c(void)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  
  _DAT_40021014 = _DAT_40021014 | 1;
  uVar1 = (_DAT_e000ed0c & 0x7ff) >> 8;
  uVar3 = uVar1 ^ 7;
  if (3 < uVar3) {
    uVar3 = 4;
  }
  uVar2 = uVar1 - 3;
  if (uVar1 < 3) {
    uVar2 = 0;
  }
  DAT_e000e411 = (char)(((~(-1 << uVar3) & 1U) << (uVar2 & 0xff)) << 4);
  _DAT_e000e100 = 0x20000;
  _DAT_40020084 = 0x7594;
  _DAT_40020088 = 0x40010c08;
  _DAT_4002008c = _DAT_20000280;
  if (-1 < (int)(_DAT_400200a4 << 7)) {
    _DAT_400200a4 = _DAT_400200a4 | 0x1000000;
  }
  _DAT_400200a4 = _DAT_400200a4 & 0xff00ffff | 0x4f0000;
  uVar3 = _DAT_40020080 & 0xb0ad | 0x30a0;
  uVar1 = uVar3;
  if (DAT_200000f4 < 0x12) {
    uVar1 = _DAT_40020080 & 0xb0af | 0x30a2;
  }
  if (DAT_200000ec == '\x02') {
    uVar1 = uVar3;
  }
  _DAT_40020080 = uVar1 | 1;
  _DAT_40000828 = 1999;
  _DAT_4000082c = 999;
  switch(DAT_200000f4) {
  case 9:
    _DAT_40000828 = 1;
    goto LAB_0801aac6;
  case 10:
  case 0xb:
    _DAT_4000082c = 9;
    _DAT_40000828 = 9;
    break;
  case 0xc:
    _DAT_40000828 = 0x13;
    goto LAB_0801aac6;
  case 0xd:
    _DAT_40000828 = 4;
    _DAT_4000082c = 99;
    break;
  case 0xe:
    _DAT_40000828 = 9;
    _DAT_4000082c = 99;
    break;
  case 0xf:
    _DAT_40000828 = 0x13;
    _DAT_4000082c = 99;
    break;
  case 0x10:
  case 0x12:
    _DAT_40000828 = 0x31;
    _DAT_4000082c = 99;
    break;
  case 0x11:
  case 0x13:
    _DAT_4000082c = 99;
    _DAT_40000828 = 99;
    break;
  case 0x14:
    _DAT_40000828 = 199;
    _DAT_4000082c = 99;
    break;
  case 0x15:
    _DAT_40000828 = 0x31;
    _DAT_4000082c = 999;
    break;
  case 0x16:
    _DAT_40000828 = 99;
    _DAT_4000082c = 999;
    break;
  case 0x17:
    _DAT_40000828 = 199;
    _DAT_4000082c = 999;
    break;
  case 0x18:
    _DAT_40000828 = 499;
    _DAT_4000082c = 999;
    break;
  case 0x19:
    _DAT_4000082c = 999;
    _DAT_40000828 = 999;
    break;
  case 0x1a:
    break;
  default:
    _DAT_40000828 = 0;
LAB_0801aac6:
    _DAT_4000082c = 9;
  }
  _DAT_40000814 = _DAT_40000814 | 1;
  _DAT_4000081c = _DAT_4000081c & 0xffffff8f | 0x60;
  _DAT_40000820 = _DAT_40000820 | 0x300;
  _DAT_4000083c = _DAT_4000082c >> 1;
  _DAT_4000080c = _DAT_4000080c | 0x100;
  _DAT_40000844 = _DAT_40000844 | 0x8000;
  _DAT_40000808 = _DAT_40000808 | 0x80;
  _DAT_40000804 = _DAT_40000804 & 0xffffef8f | 0x20;
  uVar1 = _DAT_4002101c | 4;
  if ((DAT_200000ec != '\x02') && (0x11 < DAT_200000f4)) {
    _DAT_4000042c = 99;
    _DAT_40000428 = 0;
    _DAT_40000414 = _DAT_40000414 | 1;
    _DAT_40000408 = _DAT_40000408 & 0xffffff88 | 0x35;
    _DAT_4000040c = _DAT_4000040c | 1;
    uVar1 = (_DAT_e000ed0c & 0x7ff) >> 8;
    uVar3 = uVar1 ^ 7;
    if (3 < uVar3) {
      uVar3 = 4;
    }
    uVar2 = uVar1 - 3;
    if (uVar1 < 3) {
      uVar2 = 0;
    }
    DAT_e000e41d = (undefined1)(((~(-1 << uVar3) & 1U) << (uVar2 & 0xff)) << 4);
    _DAT_e000e100 = 0x20000000;
    _DAT_40000424 = 0;
    _DAT_40000400 = _DAT_40000400 & 0xfffffc8f | 1;
    uVar1 = _DAT_4002101c | 6;
  }
  _DAT_4002101c = uVar1;
  uVar1 = _DAT_40021010 & 0xfffffffb;
  if (DAT_200000ec == '\x02') {
    _DAT_4002101c = _DAT_4002101c | 0x40;
    if (DAT_200000f4 < 0x12) {
      if (3 < DAT_200000f4) {
        _DAT_20000296 = 0x3aca;
      }
    }
    else {
      _DAT_20000296 = _DAT_200000ee * 100 + 15000;
    }
    _DAT_4000182c = 0x7594 - (uint)_DAT_20000296;
    _DAT_40001828 = 0;
    _DAT_40001814 = _DAT_40001814 | 1;
    _DAT_4000180c = _DAT_4000180c | 1;
    _DAT_40001808 = _DAT_40001808 & 0xffffff88 | 5;
    _DAT_40001800 = _DAT_40001800 & 0xfffffc8e;
    _DAT_40001824 = 0;
    uVar1 = (_DAT_e000ed0c & 0x7ff) >> 8;
    uVar3 = uVar1 ^ 7;
    if (3 < uVar3) {
      uVar3 = 4;
    }
    uVar2 = uVar1 - 3;
    if (uVar1 < 3) {
      uVar2 = 0;
    }
    DAT_e000e42b = (undefined1)(((~(-1 << uVar3) & 1U) << (uVar2 & 0xff)) << 4);
    _DAT_e000e104 = 0x800;
    uVar1 = _DAT_40021010 & 0xffffffbb;
  }
  _DAT_40021010 = uVar1;
  _DAT_40000800 = _DAT_40000800 & 0xfffffc8f | 1;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_0801ad00 @ 0801ad00 size=1304 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0801ad00(void)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  
  _DAT_40021014 = _DAT_40021014 | 3;
  uVar1 = (_DAT_e000ed0c & 0x7ff) >> 8;
  uVar3 = uVar1 ^ 7;
  if (3 < uVar3) {
    uVar3 = 4;
  }
  uVar2 = uVar1 - 3;
  if (uVar1 < 3) {
    uVar2 = 0;
  }
  DAT_e000e40f = (char)(((~(-1 << uVar3) & 1U) << (uVar2 & 0xff)) << 4);
  _DAT_e000e100 = 0x8000;
  _DAT_4002040c = 0x1d65;
  _DAT_40020410 = 0x40010c08;
  _DAT_40020414 = _DAT_20000280 + 0x582f;
  _DAT_40020420 = 0x1d65;
  _DAT_40020424 = 0x40010c08;
  _DAT_40020428 = _DAT_20000280 + 0x1d65;
  _DAT_40020034 = 0x1d65;
  _DAT_40020038 = 0x40010c08;
  _DAT_4002003c = _DAT_20000280;
  _DAT_4002005c = 0x1d65;
  _DAT_40020060 = 0x40010c08;
  _DAT_40020064 = _DAT_20000280 + 0x3aca;
  if (-1 < (int)(_DAT_400204a4 << 7)) {
    _DAT_400204a4 = _DAT_400204a4 | 0x1000000;
  }
  _DAT_40020408 = _DAT_40020408 & 0x80ad | 0x20a1;
  if (-1 < (int)(_DAT_400204a4 << 7)) {
    _DAT_400204a4 = _DAT_400204a4 | 0x1000000;
  }
  _DAT_400204a0 = _DAT_400204a0 & 0xffff0000 | 0x576f;
  _DAT_4002041c = _DAT_4002041c & 0x80ad | 0x20a1;
  if (-1 < (int)(_DAT_400200a4 << 7)) {
    _DAT_400200a4 = _DAT_400200a4 | 0x1000000;
  }
  _DAT_400200a0 = _DAT_400200a0 & 0xff00ffff | 0x470000;
  _DAT_40020030 = _DAT_40020030 & 0x80ad | 0x20a1;
  if (-1 < (int)(_DAT_400200a4 << 7)) {
    _DAT_400200a4 = _DAT_400200a4 | 0x1000000;
  }
  _DAT_400200a4 = _DAT_400200a4 & 0xffffff00 | 0x37;
  uVar1 = _DAT_40020058 & 0x80af | 0x20a2;
  if (DAT_200000ec == '\x02') {
    uVar1 = _DAT_40020058 & 0x80ad | 0x20a0;
  }
  _DAT_40020058 = uVar1 | 1;
  _DAT_4002101c = _DAT_4002101c | 0xe;
  _DAT_40021018 = _DAT_40021018 | 0x2800;
  _DAT_4000082c = 4;
  _DAT_40000828 = 0;
  _DAT_40000814 = _DAT_40000814 | 1;
  _DAT_4001342c = 3;
  _DAT_40013428 = 0;
  _DAT_40013414 = _DAT_40013414 | 1;
  _DAT_40000c2c = 3;
  _DAT_40000c28 = 0;
  _DAT_40000c14 = _DAT_40000c14 | 1;
  _DAT_4000042c = 3;
  _DAT_40000428 = 0;
  _DAT_40000414 = _DAT_40000414 | 1;
  _DAT_40012c2c = 3;
  _DAT_40012c28 = 0;
  _DAT_40012c14 = _DAT_40012c14 | 1;
  _DAT_4000081c = _DAT_4000081c & 0xffffff8f | 0x60;
  _DAT_40000820 = _DAT_40000820 | 0x300;
  _DAT_4000083c = 3;
  _DAT_4001340c = _DAT_4001340c | 0x100;
  _DAT_40000c0c = _DAT_40000c0c | 0x100;
  _DAT_4000040c = _DAT_4000040c | 0x100;
  _DAT_40012c0c = _DAT_40012c0c | 0x100;
  _DAT_40000844 = _DAT_40000844 | 0x8000;
  _DAT_40000808 = _DAT_40000808 | 0x80;
  _DAT_40000804 = _DAT_40000804 & 0xffffef8f | 0x20;
  _DAT_40013408 = _DAT_40013408 & 0xffffff88 | 0x25;
  _DAT_40000c08 = _DAT_40000c08 & 0xffffff88 | 0x25;
  _DAT_40000408 = _DAT_40000408 & 0xffffff88 | 0x35;
  _DAT_40012c08 = _DAT_40012c08 & 0xffffff88 | 0x35;
  _DAT_40000824 = 0;
  _DAT_40013424 = 3;
  _DAT_40000c24 = 1;
  _DAT_40000424 = 2;
  _DAT_40012c24 = 0;
  _DAT_40013400 = _DAT_40013400 & 0xfffffc8f | 1;
  _DAT_40000c00 = _DAT_40000c00 & 0xfffffc8f | 1;
  _DAT_40000400 = _DAT_40000400 & 0xfffffc8f | 1;
  _DAT_40012c00 = _DAT_40012c00 & 0xfffffc8f | 1;
  _DAT_40000800 = _DAT_40000800 & 0xfffffc8e | 1;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_0801b80c @ 0801b80c size=208 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0801b80c(void)

{
  uint uVar1;
  uint in_fpscr;
  float fVar2;
  float fVar3;
  undefined4 local_2c;
  undefined4 uStack_28;
  undefined4 local_24;
  undefined4 uStack_20;
  undefined4 local_1c;
  
  if ((_DAT_200002e4 == 0) || (DAT_200002e0 == '\0')) {
    _DAT_40001000 = _DAT_40001000 & 0xfffffffe;
    _DAT_40007408 = _DAT_40007408 & 0xfffff000;
    _DAT_40007404 = _DAT_40007404 | 1;
    _DAT_40007400 = _DAT_40007400 & 0xffffffc7;
  }
  else {
    uVar1 = _DAT_200002e4 * 200;
    local_1c = 0;
    local_24 = 0;
    uStack_20 = 0;
    local_2c = 0;
    uStack_28 = 0;
    fVar3 = (float)VectorUnsignedToFloat(uVar1,(byte)(in_fpscr >> 0x16) & 3);
    FUN_08020118(&local_2c);
    fVar2 = (float)VectorUnsignedToFloat(local_2c,(byte)(in_fpscr >> 0x16) & 3);
    if (uVar1 < 4000) {
      fVar3 = fVar3 * 10.0;
    }
    _DAT_4000102c = 1;
    if (uVar1 < 4000) {
      _DAT_4000102c = 0x13;
    }
    _DAT_40001028 = VectorFloatToUnsigned(fVar2 / fVar3 + -1.0,3);
    _DAT_40001014 = _DAT_40001014 | 1;
    _DAT_40001000 = _DAT_40001000 & 0xfffffffe | 1;
  }
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_0801b8dc @ 0801b8dc size=428 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0801b8dc(void)

{
  uint uVar1;
  uint in_fpscr;
  float fVar2;
  float fVar3;
  undefined4 local_34;
  undefined4 uStack_30;
  undefined4 local_2c;
  undefined4 uStack_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  
  _DAT_40021014 = _DAT_40021014 | 2;
  _DAT_4002101c = _DAT_4002101c | 0x20000010;
  _DAT_40021018 = _DAT_40021018 | 4;
  local_1c = 0x1030400;
  local_20 = 0x10;
  local_24 = 0;
  local_2c = 0;
  uStack_28 = 0;
  local_34 = 0;
  uStack_30 = 0;
  GPIO_Init(0x40010800,&local_20);
  FUN_08020118(&local_34);
  uVar1 = _DAT_200002e4 * 200;
  fVar2 = (float)VectorUnsignedToFloat(uVar1,(byte)(in_fpscr >> 0x16) & 3);
  fVar3 = (float)VectorUnsignedToFloat(local_34,(byte)(in_fpscr >> 0x16) & 3);
  if (uVar1 < 4000) {
    fVar2 = fVar2 * 10.0;
  }
  _DAT_4000102c = 1;
  if (uVar1 < 4000) {
    _DAT_4000102c = 0x13;
  }
  _DAT_40001028 = VectorFloatToUnsigned(fVar3 / fVar2 + -1.0,3);
  _DAT_40001014 = _DAT_40001014 | 1;
  _DAT_40001004 = _DAT_40001004 & 0xffffff8f | 0x20;
  _DAT_40020404 = _DAT_40020404 | 0xf00;
  _DAT_40020434 = 100;
  _DAT_40020438 = &DAT_40007408;
  _DAT_4002043c = &DAT_200002ea;
  if (-1 < (int)(_DAT_400204a4 << 7)) {
    _DAT_400204a4 = _DAT_400204a4 | 0x1000000;
  }
  _DAT_400204a0 = _DAT_400204a0 & 0xff00ffff | 0x50000;
  _DAT_40020430 = 0x6b1;
  _DAT_40007400 = _DAT_40007400 & 0xffffff07 | 0x1007;
  _DAT_40001000 = _DAT_40001000 & 0xffffff8f | 1;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08009408 @ 08009408 size=820 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Instruction at (ram,0x080096a4) overlaps instruction at (ram,0x080096a2)
    */
/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08009408(void)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  bool bVar5;
  bool bVar6;
  undefined8 uVar7;
  undefined1 local_19;
  
  DAT_200003ba = DAT_200003ba + 1;
  if (DAT_200003ba < 5) {
LAB_08009698:
    if (_DAT_40010808 << 0x17 < 0) {
      if (DAT_200003bb < 0xb) {
        if (DAT_20001eca != '\0') {
          return;
        }
        DAT_20001eca = '\x01';
      }
      else {
        if (DAT_20001eca == '\0') {
          return;
        }
        DAT_20001eca = '\0';
      }
      goto joined_r0x080096fc;
    }
  }
  else {
    if ((DAT_20001ec9 != '\0') || (-1 < _DAT_40010808 << 0x17)) {
LAB_08009444:
      if (-1 < _DAT_40010808 << 0x17) {
        DAT_200003ba = 4;
        DAT_20000004 = 100;
        DAT_20001ec9 = '\x01';
      }
      if (_DAT_40010808 << 0x17 < 0) {
        DAT_20001ec9 = '\0';
      }
      else {
        uVar2 = DAT_200003bc & 0x7f;
        if ((uVar2 - 1 < 5) || (uVar2 == 9)) {
          if ((char)DAT_200003bc < '\0') {
            DAT_200003bc = DAT_200003bc & 0x7f;
            goto LAB_0800954a;
          }
          local_19 = 10;
          xQueueGenericSend(_queue_display_events,&local_19,0xffffffff);
        }
        else if (((DAT_200003bc & 0x7f) == 0) && ((int)((uint)DAT_200003bc << 0x18) < 0)) {
          DAT_200003bc = 0;
LAB_0800954a:
          FUN_0800d75c();
        }
      }
      goto LAB_08009698;
    }
    _DAT_4001240c = _DAT_4001240c | 0xe00;
    _DAT_40012434 = _DAT_40012434 & 0xffffffe0 | 0xd;
    _DAT_40012408 = _DAT_40012408 | 0x400000;
    do {
      if (0x7fffffff < (uint)(_DAT_40012400 << 0x1e)) break;
    } while (-1 < _DAT_40012400 << 0x1e);
    uVar7 = FUN_08033d28(_DAT_4001244c & 0xffff);
    uVar7 = FUN_08033ecc((int)uVar7,(int)((ulonglong)uVar7 >> 0x20),(int)uRam08009738,
                         (int)((ulonglong)uRam08009738 >> 0x20));
    uVar3 = (undefined4)((ulonglong)uVar7 >> 0x20);
    FUN_0803379c((int)uVar7,uVar3,(int)uVar7,uVar3);
    FUN_08033738();
    uVar7 = FUN_080344c0();
    uVar4 = (undefined4)((ulonglong)uVar7 >> 0x20);
    uVar3 = (undefined4)uVar7;
    iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009740,(int)((ulonglong)DAT_08009740 >> 0x20));
    if (iVar1 == 0) {
      iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009748,(int)((ulonglong)DAT_08009748 >> 0x20));
      if (iVar1 == 0) {
        iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009750,(int)((ulonglong)DAT_08009750 >> 0x20));
        if (iVar1 == 0) {
          iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009758,(int)((ulonglong)DAT_08009758 >> 0x20))
          ;
          if (iVar1 == 0) {
            iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009760,
                                 (int)((ulonglong)DAT_08009760 >> 0x20));
            if (iVar1 == 0) {
              iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009768,
                                   (int)((ulonglong)DAT_08009768 >> 0x20));
              goto LAB_080095a6;
            }
            DAT_200003bb = 0x3c;
          }
          else {
            DAT_200003bb = 0x46;
          }
        }
        else {
          DAT_200003bb = 0x50;
        }
      }
      else {
        DAT_200003bb = 0x5a;
      }
    }
    else {
      DAT_200003bb = 100;
    }
    while( true ) {
      if ((DAT_200003bc - 1 < 5) || (DAT_200003bc == 9)) {
        local_19 = 7;
        xQueueGenericSend(_queue_display_events,&local_19,0xffffffff);
      }
      if (DAT_20000004 <= DAT_200003bb) {
        DAT_200003bb = DAT_20000004;
      }
      DAT_20000004 = DAT_200003bb;
      if (5 < DAT_200003bb) {
        DAT_200003ba = 4;
        goto LAB_08009698;
      }
      if (-1 < (char)DAT_200003bc) {
        DAT_200003bc = DAT_200003bc | 0x80;
        local_19 = 0x22;
        xQueueGenericSend(_queue_display_events,&local_19,0xffffffff);
      }
      local_19 = 0x23;
      xQueueGenericSend(_queue_display_events,&local_19,0xffffffff);
      bVar6 = 0xe < DAT_200003ba;
      if (!bVar6) {
        if (4 < DAT_200003ba) goto LAB_08009444;
        goto LAB_08009698;
      }
      bVar5 = false;
      iVar1 = shutdown_or_poweroff();
      if (!bVar6 || bVar5) break;
LAB_080095a6:
      if (iVar1 == 0) {
        iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009770,(int)((ulonglong)DAT_08009770 >> 0x20));
        if (iVar1 == 0) {
          iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009778,(int)((ulonglong)DAT_08009778 >> 0x20))
          ;
          if (iVar1 == 0) {
            iVar1 = FUN_08034532(uVar3,uVar4,(int)DAT_08009780,
                                 (int)((ulonglong)DAT_08009780 >> 0x20));
            DAT_200003bb = 5;
            if (iVar1 != 0) {
              DAT_200003bb = 0xf;
            }
          }
          else {
            DAT_200003bb = 0x1e;
          }
        }
        else {
          DAT_200003bb = 0x28;
        }
      }
      else {
        DAT_200003bb = 0x32;
      }
    }
  }
  if (DAT_20001eca != '\x01') {
    return;
  }
  DAT_20001eca = '\0';
joined_r0x080096fc:
  if ((DAT_200003bc - 1 < 5) || (DAT_200003bc == 9)) {
    local_19 = 9;
    xQueueGenericSend(_queue_display_events,&local_19,0xffffffff);
    return;
  }
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== EXINT0_IRQHandler @ 08009360 size=166 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void EXINT0_IRQHandler(void)

{
  if ((_DAT_40010414 & 1) == 0) {
    return;
  }
  if (DAT_200000ec == '\x02') {
    if ((_DAT_20000286 != 0) && ((0x7594U - _DAT_40020084 & 0xffff) < (uint)_DAT_20000296)) {
      _DAT_20000296 = _DAT_20000296 - (short)(0x7594U - _DAT_40020084);
      _DAT_4000182c = 0x7594 - (uint)_DAT_20000296;
      _DAT_40001828 = 0;
      _DAT_40001814 = _DAT_40001814 | 1;
    }
    _DAT_40001800 = _DAT_40001800 | 1;
    DAT_200000f5 = 0;
  }
  _DAT_40010400 = 0;
  _DAT_40010408 = 0;
  _DAT_4001040c = 0;
  _DAT_40010404 = 0;
  _DAT_40010414 = 1;
  return;
}

 (GhidraScript)  
INFO  REPORT: Save succeeded for processed file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
