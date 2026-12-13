openjdk version "25.0.5.1" 2026-11-17
OpenJDK Runtime Environment (nix) (build 25.0.5.1+2)
OpenJDK 64-Bit Server VM (nix) (build 25.0.5.1+2, mixed mode)
INFO  Using log config file: jar:file:/nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Framework/Generic/lib/Generic.jar!/generic.log4j.xml (LoggingInitialization)  
INFO  Using log file: /home/normal/.config/ghidra/ghidra_12.2_NIX/application.log (LoggingInitialization)  
INFO  Loading user preferences: /home/normal/.config/ghidra/ghidra_12.2_NIX/preferences (Preferences)  
INFO  Searching for classes... (ClassSearcher)  
INFO  Class search complete (894 ms) (ClassSearcher)  
INFO  Initializing SSL Context (DefaultSSLContextInitializer)  
INFO  Initializing Random Number Generator... (SecureRandomFactory)  
INFO  Random Number Generator initialization complete: NativePRNGNonBlocking (SecureRandomFactory)  
ERROR No readable OS CA certificate bundle found among known Linux/BSD locations.
The process may lack read permission, the ca-certificates package may not
be installed (common in minimal container images), or this OS distro's layout
isn't currently supported.
 (UnixSystemTrustKeyStoreUtil)  
INFO  Loaded 118 trusted CA certificates from the Java default trust store. (DefaultTrustManagerFactory)  
INFO  Headless startup complete (1818 ms) (AnalyzeHeadless)  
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
INFO  REPORT: Execute script: DecompileAt.java '0x08008834' '0x08019f38' '0x08024c34' '0x08024b88' '0x08024bd4' '0x08024d40' '0x08024df4' '0x08024e44'  (HeadlessAnalyzer)  
INFO  SCRIPT: /home/normal/Code/DSO510/ghidra-scripts/DecompileAt.java (HeadlessAnalyzer)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08008834 @ 08008834 size=398 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08008834(int param_1)

{
  ushort *puVar1;
  uint uVar2;
  ushort *puVar3;
  uint in_fpscr;
  float fVar4;
  float fVar5;
  float fVar6;
  
  switch(param_1) {
  case 0:
    uVar2 = 0xf800;
    goto LAB_0800888c;
  case 1:
    uVar2 = 0xf800;
    goto LAB_080088ae;
  case 2:
    _DAT_40011010 = 0x10;
    _DAT_40011810 = 0x20;
    _DAT_40011814 = 0x10;
    break;
  case 3:
    uVar2 = 0xf800;
    goto LAB_0800892c;
  case 4:
    uVar2 = 0xf800;
    goto LAB_08008902;
  case 5:
    uVar2 = 0xf804;
LAB_0800888c:
    *(undefined4 *)(&DAT_40011810 + (uVar2 | 0xffff0000)) = 0x10;
LAB_080088ca:
    _DAT_40011814 = 0x10;
    break;
  case 6:
    uVar2 = 0xf804;
LAB_080088ae:
    *(undefined4 *)(&DAT_40011810 + (uVar2 | 0xffff0000)) = 0x10;
    _DAT_40011810 = 0x40;
    goto LAB_080088ca;
  case 7:
    _DAT_40011014 = 0x10;
    _DAT_40011810 = 0x20;
    _DAT_40011814 = 0x10;
    break;
  case 8:
    uVar2 = 0xf804;
LAB_0800892c:
    *(undefined4 *)(&DAT_40011810 + (uVar2 | 0xffff0000)) = 0x10;
    _DAT_40011814 = 0x20;
    _DAT_40011810 = 0x10;
    break;
  case 9:
    uVar2 = 0xf804;
LAB_08008902:
    *(undefined4 *)(&DAT_40011810 + (uVar2 | 0xffff0000)) = 0x10;
    _DAT_40011814 = 0x20;
    _DAT_40011810 = 0x10;
  }
  if (DAT_200000f4 < 10) {
    param_1 = param_1 * 2;
    if (DAT_200000f4 == 9) {
      puVar1 = (ushort *)(&DAT_20000252 + param_1);
      puVar3 = (ushort *)(&DAT_20000216 + param_1);
    }
    else {
      puVar1 = (ushort *)(&DAT_20000266 + param_1);
      puVar3 = (ushort *)(&DAT_2000022a + param_1);
    }
  }
  else {
    puVar1 = (ushort *)(&DAT_2000023e + param_1 * 2);
    puVar3 = (ushort *)(&DAT_20000202 + param_1 * 2);
  }
  fVar4 = (float)VectorSignedToFloat((uint)*puVar1 - (uint)*puVar3,(byte)(in_fpscr >> 0x16) & 3);
  fVar5 = (float)VectorSignedToFloat(DAT_200000ea + 100,(byte)(in_fpscr >> 0x16) & 3);
  fVar6 = (float)VectorUnsignedToFloat((uint)*puVar3,(byte)(in_fpscr >> 0x16) & 3);
  _DAT_40002034 = VectorFloatToUnsigned((fVar4 / DAT_080089cc) * fVar5 + fVar6,3);
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08019f38 @ 08019f38 size=542 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08019f38(void)

{
  undefined4 local_34;
  uint local_30;
  undefined4 local_2c;
  undefined4 uStack_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  
  local_1c = 0x1080400;
  local_20 = 4;
  local_24 = 0;
  local_2c = 0;
  uStack_28 = 0;
  local_34 = 0;
  local_30 = 0;
  FUN_08020118(&local_34);
  _DAT_40021018 = _DAT_40021018 | 0x28000c;
  _DAT_4002101c = _DAT_4002101c | 0x100;
  GPIO_Init(0x40010800,&local_20);
  local_20 = 8;
  GPIO_Init(0x40010800,&local_20);
  local_20 = 0x200;
  GPIO_Init(0x40010c00,&local_20);
  local_20 = 0x80;
  GPIO_Init(0x40010800,&local_20);
  _DAT_40014c34 = (uint)DAT_200003b5;
  _DAT_40014c2c = 99;
  _DAT_40014c28 = local_30 / 100000 - 1;
  _DAT_40014c14 = _DAT_40014c14 | 1;
  _DAT_40014c04 = _DAT_40014c04 & 0xfffffaff | 0x500;
  _DAT_40014c18 = _DAT_40014c18 | 0x7070;
  _DAT_40014c20 = _DAT_40014c20 | 0x33;
  _DAT_40014c38 = 0x32;
  _DAT_40014c44 = _DAT_40014c44 | 0x8000;
  _DAT_40014c00 = _DAT_40014c00 & 0xffffff8f | 1;
  _DAT_4001542c = 99;
  _DAT_40015428 = local_30 / 200000 - 1;
  _DAT_40015414 = _DAT_40015414 | 1;
  _DAT_40015404 = _DAT_40015404 & 0xfffffeff | 0x100;
  _DAT_40015418 = _DAT_40015418 | 0x70;
  _DAT_40015420 = _DAT_40015420 | 3;
  _DAT_40015434 = 0;
  _DAT_40015444 = _DAT_40015444 | 0x8000;
  _DAT_40015400 = _DAT_40015400 & 0xffffff8f | 1;
  _DAT_4000202c = 0xffe;
  _DAT_40002028 = 0;
  _DAT_40002014 = _DAT_40002014 | 1;
  _DAT_40002004 = _DAT_40002004 & 0xfffffeff | 0x100;
  _DAT_40002018 = _DAT_40002018 | 0x70;
  _DAT_40002020 = _DAT_40002020 | 3;
  _DAT_40002034 = 0x834;
  _DAT_40002044 = _DAT_40002044 | 0x8000;
  _DAT_40002000 = _DAT_40002000 & 0xffffff8f | 1;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08024c34 @ 08024c34 size=268 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08024c34(void)

{
  undefined1 local_34;
  undefined1 local_33;
  undefined1 local_32;
  undefined1 local_31;
  undefined1 local_30;
  undefined1 local_2f;
  undefined1 local_2e;
  undefined1 local_2d;
  undefined4 local_2c;
  undefined1 local_28;
  undefined1 local_27;
  undefined1 local_26;
  undefined1 local_25;
  
  FUN_080201fc(0x1c000f);
  FUN_080201fc(0x180000);
  FUN_080201fc(0x180004);
  FUN_080201fc(0x180004);
  FUN_080201fc(0x180004);
  FUN_080201fc(0x180005);
  FUN_0802619c(0x28180403);
  local_28 = 0;
  local_27 = 0x18;
  local_26 = 0x10;
  local_25 = 1;
  local_2c = 0x1000;
  GPIO_Init(0x40011400,&local_2c);
  local_27 = 0x18;
  local_26 = 8;
  local_2c = 0x400;
  GPIO_Init(0x40011000,&local_2c);
  local_27 = 0x18;
  local_26 = 8;
  local_2c = 0x800;
  GPIO_Init(0x40011000,&local_2c);
  local_27 = 0x18;
  local_26 = 8;
  local_2c = 0x1000;
  GPIO_Init(0x40011000,&local_2c);
  _DAT_40011410 = 0x1000;
  FUN_0802d8f0(&local_34);
  local_34 = 0;
  local_33 = 1;
  local_32 = 0;
  local_31 = 0;
  local_30 = 0;
  local_2f = 1;
  local_2e = 1;
  local_2d = 1;
  FUN_0802d944(&local_34);
  FUN_0802d900();
  FUN_08024bd4();
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08024b88 @ 08024b88 size=76 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08024b88(uint param_1)

{
  undefined1 uStack_b;
  undefined1 uStack_a;
  
  FUN_0802501c();
  _DAT_40011414 = 0x1000;
  FUN_08024dbc(0x20);
  uStack_a = (undefined1)(param_1 >> 0x10);
  FUN_08024dbc(uStack_a);
  uStack_b = (undefined1)(param_1 >> 8);
  FUN_08024dbc(uStack_b);
  FUN_08024dbc(param_1 & 0xff);
  _DAT_40011410 = 0x1000;
  FUN_08024df4();
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08024bd4 @ 08024bd4 size=96 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08024bd4(void)

{
  _DAT_40011414 = 0x1000;
  FUN_08024dbc(0x90);
  FUN_08024dbc(0);
  FUN_08024dbc(0);
  FUN_08024dbc(0);
  FUN_08024db0();
  FUN_08024db0();
  _DAT_40011410 = 0x1000;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08024d40 @ 08024d40 size=112 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08024d40(undefined1 *param_1,uint param_2,short param_3)

{
  undefined1 uVar1;
  short local_12;
  undefined1 uStack_f;
  undefined1 uStack_e;
  undefined1 *local_c;
  
  _DAT_40011414 = 0x1000;
  FUN_08024dbc(3);
  uStack_e = (undefined1)(param_2 >> 0x10);
  FUN_08024dbc(uStack_e);
  uStack_f = (undefined1)(param_2 >> 8);
  FUN_08024dbc(uStack_f);
  FUN_08024dbc(param_2 & 0xff);
  local_12 = param_3;
  local_c = param_1;
  while( true ) {
    if (local_12 == 0) break;
    uVar1 = FUN_08024dbc(0xff);
    *local_c = uVar1;
    local_c = local_c + 1;
    local_12 = local_12 + -1;
  }
  _DAT_40011410 = 0x1000;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08024df4 @ 08024df4 size=78 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_08024df4(void)

{
  byte bVar1;
  
  _DAT_40011414 = 0x1000;
  FUN_08024dbc(5);
  do {
    bVar1 = FUN_08024dbc(0xff);
  } while ((bVar1 & 1) != 0);
  _DAT_40011410 = 0x1000;
  return;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08024e44 @ 08024e44 size=320 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
void FUN_08024e44(int param_1,uint param_2,ushort param_3)

{
  uint local_24;
  uint local_20;
  uint local_1c;
  uint local_18;
  ushort local_12;
  uint local_10;
  int local_c;
  
  local_1c = param_2 >> 0xc;
  local_20 = param_2 & 0xfff;
  local_24 = 0x1000 - local_20;
  local_12 = param_3;
  local_10 = param_2;
  local_c = param_1;
  if (param_3 <= local_24) {
    local_24 = (uint)param_3;
  }
  while( true ) {
    FUN_08024d40(0x20000480,local_1c << 0xc,0x1000);
    for (local_18 = 0; (local_18 < local_24 && (*(char *)(local_20 + local_18 + 0x20000480) == -1));
        local_18 = local_18 + 1) {
    }
    if (local_18 < local_24) {
      FUN_08024b88(local_1c << 0xc);
      for (local_18 = 0; local_18 < local_24; local_18 = local_18 + 1) {
        *(undefined1 *)(local_18 + local_20 + 0x20000480) = *(undefined1 *)(local_c + local_18);
      }
      FUN_08024f84(0x20000480,local_1c << 0xc,0x1000);
    }
    else {
      FUN_08024f84(local_c,local_10,local_24 & 0xffff);
    }
    if (local_24 == local_12) break;
    local_1c = local_1c + 1;
    local_20 = 0;
    local_c = local_24 + local_c;
    local_10 = local_24 + local_10;
    local_12 = local_12 - (short)local_24;
    if (local_12 < 0x1001) {
      local_24 = (uint)local_12;
    }
    else {
      local_24 = 0x1000;
    }
  }
  return;
}

 (GhidraScript)  
INFO  REPORT: Save succeeded for processed file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
