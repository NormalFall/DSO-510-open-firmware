openjdk version "25.0.5.1" 2026-11-17
OpenJDK Runtime Environment (nix) (build 25.0.5.1+2)
OpenJDK 64-Bit Server VM (nix) (build 25.0.5.1+2, mixed mode)
INFO  Using log config file: jar:file:/nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Framework/Generic/lib/Generic.jar!/generic.log4j.xml (LoggingInitialization)  
INFO  Using log file: /home/normal/.config/ghidra/ghidra_12.2_NIX/application.log (LoggingInitialization)  
INFO  Loading user preferences: /home/normal/.config/ghidra/ghidra_12.2_NIX/preferences (Preferences)  
INFO  Searching for classes... (ClassSearcher)  
INFO  Class search complete (876 ms) (ClassSearcher)  
INFO  Initializing SSL Context (DefaultSSLContextInitializer)  
INFO  Initializing Random Number Generator... (SecureRandomFactory)  
INFO  Random Number Generator initialization complete: NativePRNGNonBlocking (SecureRandomFactory)  
ERROR No readable OS CA certificate bundle found among known Linux/BSD locations.
The process may lack read permission, the ca-certificates package may not
be installed (common in minimal container images), or this OS distro's layout
isn't currently supported.
 (UnixSystemTrustKeyStoreUtil)  
INFO  Loaded 118 trusted CA certificates from the Java default trust store. (DefaultTrustManagerFactory)  
INFO  Headless startup complete (1755 ms) (AnalyzeHeadless)  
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
INFO  REPORT: Execute script: DecompileAt.java '0x0802ef00' '0x0802dc28' '0x0802db54'  (HeadlessAnalyzer)  
INFO  SCRIPT: /home/normal/Code/DSO510/ghidra-scripts/DecompileAt.java (HeadlessAnalyzer)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== timer1_cb_10ms @ 0802ef00 size=620 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void timer1_cb_10ms(void)

{
  ushort uVar1;
  int *piVar2;
  ushort *puVar3;
  uint uVar4;
  char cVar5;
  byte bVar6;
  uint in_fpscr;
  float fVar7;
  char local_21;
  
  uVar1 = _DAT_20001ebc;
  piVar2 = &DAT_080349fc;
  puVar3 = &DAT_08034a1e;
  cVar5 = '\0';
  uVar4 = 0;
  bVar6 = 0;
  local_21 = '\0';
  while( true ) {
    if ((*(uint *)(piVar2[-1] + 8) & (uint)puVar3[-1]) == (uint)puVar3[-1]) {
      if ((1 < *(byte *)(uVar4 + 0x20001ebf)) && (*(byte *)(uVar4 + 0x20001ebf) < 0x46)) {
        local_21 = (&key_scan_codes)[uVar4];
        bVar6 = bVar6 + 1;
        cVar5 = local_21;
      }
      *(undefined1 *)(uVar4 + 0x20001ebf) = 0;
    }
    else {
      if (*(byte *)(uVar4 + 0x20001ebf) != 0xff) {
        *(char *)(uVar4 + 0x20001ebf) = *(char *)(uVar4 + 0x20001ebf) + '\x01';
      }
      if (*(char *)(uVar4 + 0x20001ebf) == 'F') {
        local_21 = *(char *)(uVar4 + 0x80349ed);
        bVar6 = bVar6 + 1;
        cVar5 = local_21;
      }
      if (((uVar1 >> (uVar4 & 0xff) & 1) != 0) && (*(char *)(uVar4 + 0x20001ebf) == 'H')) {
        local_21 = (&key_scan_codes)[uVar4];
        bVar6 = bVar6 + 1;
        *(char *)(uVar4 + 0x20001ebf) = *(char *)(uVar4 + 0x20001ebf) + -1;
        cVar5 = local_21;
      }
    }
    if (uVar4 == 8) break;
    if ((*(uint *)(*piVar2 + 8) & (uint)*puVar3) == (uint)*puVar3) {
      if ((1 < *(byte *)(uVar4 + 0x20001ec0)) && (*(byte *)(uVar4 + 0x20001ec0) < 0x46)) {
        local_21 = (&DAT_080349e5)[uVar4];
        bVar6 = bVar6 + 1;
        cVar5 = local_21;
      }
      *(undefined1 *)(uVar4 + 0x20001ec0) = 0;
    }
    else {
      if (*(byte *)(uVar4 + 0x20001ec0) != 0xff) {
        *(char *)(uVar4 + 0x20001ec0) = *(char *)(uVar4 + 0x20001ec0) + '\x01';
      }
      if (*(char *)(uVar4 + 0x20001ec0) == 'F') {
        local_21 = *(char *)(uVar4 + 0x80349ee);
        bVar6 = bVar6 + 1;
        cVar5 = local_21;
      }
      if (((uVar1 >> (uVar4 + 1 & 0xff) & 1) != 0) && (*(char *)(uVar4 + 0x20001ec0) == 'H')) {
        local_21 = (&DAT_080349e5)[uVar4];
        bVar6 = bVar6 + 1;
        *(char *)(uVar4 + 0x20001ec0) = *(char *)(uVar4 + 0x20001ec0) + -1;
        cVar5 = local_21;
      }
    }
    uVar4 = uVar4 + 2;
    piVar2 = piVar2 + 2;
    puVar3 = puVar3 + 2;
  }
  if ((bVar6 < 2) && (cVar5 != '\0')) {
    xQueueGenericSend(_queue_key_events,&local_21,0);
  }
  if (_DAT_40015434 != 0) {
    DAT_20001ec8 = DAT_20001ec8 + 1;
    if (DAT_20001ec8 < 0xb) goto LAB_0802f090;
    _DAT_40015434 = 0;
  }
  DAT_20001ec8 = 0;
LAB_0802f090:
  DAT_200000fc = DAT_200000fc + 1;
  if (99 < DAT_200000fc) {
    DAT_200000fc = 0;
  }
  if ((DAT_2000029d < 2) || (DAT_2000029d == 0xff)) {
    DAT_200002b0 = 0;
  }
  else {
    DAT_200002b0 = DAT_200002b0 + 1;
    if (100 < DAT_200002b0) {
      DAT_2000029d = 0;
    }
  }
  if (DAT_200000f9 != -1) {
    DAT_200000f9 = DAT_200000f9 + '\x01';
  }
  if (DAT_2000028c != '\0') {
    DAT_2000028c = DAT_2000028c + -1;
  }
  cVar5 = DAT_20000105 + '\x01';
  if (DAT_20000105 == '\0') {
    _DAT_40000024 = 0;
  }
  DAT_20000105 = cVar5;
  if (cVar5 == '3') {
    fVar7 = (float)VectorUnsignedToFloat(_DAT_40000024,(byte)(in_fpscr >> 0x16) & 3);
    _DAT_2000010c = (int)(fVar7 + fVar7);
    if (_DAT_2000010c == 0) {
      _DAT_20000110 = 0;
    }
    else {
      _DAT_20000110 = 1000000000 / _DAT_2000010c;
    }
    DAT_20000105 = '\0';
    DAT_20000200 = DAT_20000201;
    DAT_20000201 = 0;
  }
  if (_DAT_200000f2 != 0) {
    _DAT_200000f2 = _DAT_200000f2 + -1;
  }
  if (((DAT_200000ec != '\x02') && (1 < DAT_20000284)) && (DAT_20000284 != 0xff)) {
    DAT_20000284 = DAT_20000284 + 1;
  }
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== task_key @ 0802dc28 size=124 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void task_key(void)

{
  int iVar1;
  byte bStack_1;
  
  bStack_1 = 0;
  do {
    do {
      iVar1 = xQueueReceive(_queue_key_events,&bStack_1,0xffffffff);
    } while (iVar1 != 1);
    if ((DAT_2000029d & 0xfe) == 2) {
      DAT_2000029d = 0;
LAB_0802dc90:
      if (DAT_200000f6 == '\0' && DAT_200000f7 == '\0') {
        (**(code **)((uint)bStack_1 * 4 + 0x802dca4))();
      }
    }
    else if ((DAT_2000029d != 1) && (DAT_2000029d != 0xff)) goto LAB_0802dc90;
    if (DAT_200003b6 != 0) {
      _DAT_40015434 = (uint)DAT_200003b6;
    }
    _DAT_200003c0 = 0;
  } while( true );
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== task_display @ 0802db54 size=210 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void task_display(void)

{
  bool bVar1;
  int iVar2;
  byte bStack_1;
  
LAB_0802db92:
  iVar2 = xQueueReceive(_queue_display_events,&bStack_1,0);
  if (iVar2 != 1) goto code_r0x0802dba0;
  goto LAB_0802db88;
code_r0x0802dba0:
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(0x10);
  }
  InstructionSynchronizationBarrier(0xf);
  DataSynchronizationBarrier(0xf);
  if ((_DAT_20000000 == 0) && ((_DAT_e000ed04 & 0xff) != 0)) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(0x10);
    }
    InstructionSynchronizationBarrier(0xf);
    DataSynchronizationBarrier(0xf);
    do {
                    /* WARNING: Do nothing block with infinite loop */
    } while( true );
  }
  if (*_sem_display == 0) {
    iVar2 = _sem_display[2];
  }
  else {
    iVar2 = 0;
  }
  if (_DAT_20000000 == -1) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(0x10);
    }
    InstructionSynchronizationBarrier(0xf);
    DataSynchronizationBarrier(0xf);
    do {
                    /* WARNING: Do nothing block with infinite loop */
    } while( true );
  }
  if ((_DAT_20000000 == 0) && (bVar1 = (bool)isCurrentModePrivileged(), bVar1)) {
    setBasePriority(0);
  }
  if (iVar2 == 0) {
    xQueueGenericSend(_sem_display,0,0);
  }
  iVar2 = xQueueReceive(_queue_display_events,&bStack_1,0xffffffff);
  if (iVar2 == 1) {
LAB_0802db88:
    (*(code *)(&display_handler_table)[bStack_1])();
  }
  goto LAB_0802db92;
}

 (GhidraScript)  
INFO  REPORT: Save succeeded for processed file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
