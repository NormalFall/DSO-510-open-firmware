openjdk version "25.0.5.1" 2026-11-17
OpenJDK Runtime Environment (nix) (build 25.0.5.1+2)
OpenJDK 64-Bit Server VM (nix) (build 25.0.5.1+2, mixed mode)
INFO  Using log config file: jar:file:/nix/store/j4zma55fp1ba5nv5pi47vrpimjl5n8bp-ghidra-12.2/lib/ghidra/Ghidra/Framework/Generic/lib/Generic.jar!/generic.log4j.xml (LoggingInitialization)  
INFO  Using log file: /home/normal/.config/ghidra/ghidra_12.2_NIX/application.log (LoggingInitialization)  
INFO  Loading user preferences: /home/normal/.config/ghidra/ghidra_12.2_NIX/preferences (Preferences)  
INFO  Searching for classes... (ClassSearcher)  
INFO  Class search complete (903 ms) (ClassSearcher)  
INFO  Initializing SSL Context (DefaultSSLContextInitializer)  
INFO  Initializing Random Number Generator... (SecureRandomFactory)  
INFO  Random Number Generator initialization complete: NativePRNGNonBlocking (SecureRandomFactory)  
ERROR No readable OS CA certificate bundle found among known Linux/BSD locations.
The process may lack read permission, the ca-certificates package may not
be installed (common in minimal container images), or this OS distro's layout
isn't currently supported.
 (UnixSystemTrustKeyStoreUtil)  
INFO  Loaded 118 trusted CA certificates from the Java default trust store. (DefaultTrustManagerFactory)  
INFO  Headless startup complete (1749 ms) (AnalyzeHeadless)  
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
INFO  REPORT: Execute script: DecompileAt.java '0x080290f8' '0x08007654' '0x0800af00' '0x08019f38' '0x0801b8dc' '0x08024c34'  (HeadlessAnalyzer)  
INFO  SCRIPT: /home/normal/Code/DSO510/ghidra-scripts/DecompileAt.java (HeadlessAnalyzer)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== main @ 080290f8 size=9516 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Removing unreachable block (ram,0x08029b52) */
/* WARNING: Removing unreachable block (ram,0x08029342) */
/* WARNING: Removing unreachable block (ram,0x0802931a) */
/* WARNING: Removing unreachable block (ram,0x080292f0) */
/* WARNING: Removing unreachable block (ram,0x0802930c) */
/* WARNING: Removing unreachable block (ram,0x0802930e) */
/* WARNING: Removing unreachable block (ram,0x08029314) */
/* WARNING: Removing unreachable block (ram,0x08029322) */
/* WARNING: Removing unreachable block (ram,0x08029324) */
/* WARNING: Removing unreachable block (ram,0x08029344) */
/* WARNING: Removing unreachable block (ram,0x08029348) */
/* WARNING: Removing unreachable block (ram,0x0802934a) */
/* WARNING: Removing unreachable block (ram,0x0802935c) */
/* WARNING: Removing unreachable block (ram,0x08029368) */
/* WARNING: Removing unreachable block (ram,0x08029352) */
/* WARNING: Removing unreachable block (ram,0x08029364) */
/* WARNING: Removing unreachable block (ram,0x08029376) */
/* WARNING: Removing unreachable block (ram,0x0802946a) */
/* WARNING: Removing unreachable block (ram,0x0802946e) */
/* WARNING: Removing unreachable block (ram,0x080295e8) */
/* WARNING: Removing unreachable block (ram,0x080295f2) */
/* WARNING: Removing unreachable block (ram,0x080295fc) */
/* WARNING: Removing unreachable block (ram,0x08029606) */
/* WARNING: Removing unreachable block (ram,0x08029610) */
/* WARNING: Removing unreachable block (ram,0x0802963c) */
/* WARNING: Removing unreachable block (ram,0x08029646) */
/* WARNING: Removing unreachable block (ram,0x08029650) */
/* WARNING: Removing unreachable block (ram,0x0802965a) */
/* WARNING: Removing unreachable block (ram,0x08029664) */
/* WARNING: Removing unreachable block (ram,0x08029690) */
/* WARNING: Removing unreachable block (ram,0x0802969a) */
/* WARNING: Removing unreachable block (ram,0x080296a4) */
/* WARNING: Removing unreachable block (ram,0x080296ae) */
/* WARNING: Removing unreachable block (ram,0x080296b8) */
/* WARNING: Removing unreachable block (ram,0x080296e6) */
/* WARNING: Removing unreachable block (ram,0x08029700) */
/* WARNING: Removing unreachable block (ram,0x080296ec) */
/* WARNING: Removing unreachable block (ram,0x08029710) */
/* WARNING: Removing unreachable block (ram,0x0802971c) */
/* WARNING: Removing unreachable block (ram,0x08029726) */
/* WARNING: Removing unreachable block (ram,0x08029730) */
/* WARNING: Removing unreachable block (ram,0x0802973a) */
/* WARNING: Removing unreachable block (ram,0x08029744) */
/* WARNING: Removing unreachable block (ram,0x080296d8) */
/* WARNING: Removing unreachable block (ram,0x08029746) */
/* WARNING: Removing unreachable block (ram,0x08029902) */
/* WARNING: Removing unreachable block (ram,0x0802990c) */
/* WARNING: Removing unreachable block (ram,0x08029914) */
/* WARNING: Removing unreachable block (ram,0x08029920) */
/* WARNING: Removing unreachable block (ram,0x08029922) */
/* WARNING: Removing unreachable block (ram,0x0802992a) */
/* WARNING: Removing unreachable block (ram,0x08029930) */
/* WARNING: Removing unreachable block (ram,0x08029934) */
/* WARNING: Removing unreachable block (ram,0x08029952) */
/* WARNING: Removing unreachable block (ram,0x0802996c) */
/* WARNING: Removing unreachable block (ram,0x08029958) */
/* WARNING: Removing unreachable block (ram,0x0802997c) */
/* WARNING: Removing unreachable block (ram,0x08029988) */
/* WARNING: Removing unreachable block (ram,0x08029992) */
/* WARNING: Removing unreachable block (ram,0x0802999c) */
/* WARNING: Removing unreachable block (ram,0x080299a6) */
/* WARNING: Removing unreachable block (ram,0x080299b0) */
/* WARNING: Removing unreachable block (ram,0x08029944) */
/* WARNING: Removing unreachable block (ram,0x080299b2) */
/* WARNING: Removing unreachable block (ram,0x080299ee) */
/* WARNING: Removing unreachable block (ram,0x08029a20) */
/* WARNING: Removing unreachable block (ram,0x08029a58) */
/* WARNING: Removing unreachable block (ram,0x08029a64) */
/* WARNING: Removing unreachable block (ram,0x08029b48) */
/* WARNING: Removing unreachable block (ram,0x08029b60) */
/* WARNING: Removing unreachable block (ram,0x08029bc0) */
/* WARNING: Removing unreachable block (ram,0x08029c28) */
/* WARNING: Removing unreachable block (ram,0x08029c5e) */
/* WARNING: Removing unreachable block (ram,0x08029ee4) */
/* WARNING: Removing unreachable block (ram,0x08029ef6) */
/* WARNING: Removing unreachable block (ram,0x08029f52) */
/* WARNING: Removing unreachable block (ram,0x08029f5a) */
/* WARNING: Removing unreachable block (ram,0x08029ff0) */
/* WARNING: Removing unreachable block (ram,0x0802a008) */
/* WARNING: Removing unreachable block (ram,0x0802a074) */
/* WARNING: Removing unreachable block (ram,0x08029f66) */
/* WARNING: Removing unreachable block (ram,0x0802a076) */
/* WARNING: Removing unreachable block (ram,0x0802a084) */
/* WARNING: Removing unreachable block (ram,0x0802a08a) */
/* WARNING: Removing unreachable block (ram,0x0802a08e) */
/* WARNING: Removing unreachable block (ram,0x0802a0fa) */
/* WARNING: Removing unreachable block (ram,0x08029f6c) */
/* WARNING: Removing unreachable block (ram,0x08029f84) */
/* WARNING: Removing unreachable block (ram,0x08029fee) */
/* WARNING: Removing unreachable block (ram,0x08029f2c) */
/* WARNING: Removing unreachable block (ram,0x08029f3c) */
/* WARNING: Removing unreachable block (ram,0x08029f42) */
/* WARNING: Removing unreachable block (ram,0x08029f46) */
/* WARNING: Removing unreachable block (ram,0x08029c6e) */
/* WARNING: Removing unreachable block (ram,0x08029c8e) */
/* WARNING: Removing unreachable block (ram,0x08029c9c) */
/* WARNING: Removing unreachable block (ram,0x08029cec) */
/* WARNING: Removing unreachable block (ram,0x08029d28) */
/* WARNING: Removing unreachable block (ram,0x08029d30) */
/* WARNING: Removing unreachable block (ram,0x08029dd2) */
/* WARNING: Removing unreachable block (ram,0x08029de4) */
/* WARNING: Removing unreachable block (ram,0x08029e50) */
/* WARNING: Removing unreachable block (ram,0x08029d44) */
/* WARNING: Removing unreachable block (ram,0x08029e52) */
/* WARNING: Removing unreachable block (ram,0x08029e64) */
/* WARNING: Removing unreachable block (ram,0x08029e68) */
/* WARNING: Removing unreachable block (ram,0x08029e6e) */
/* WARNING: Removing unreachable block (ram,0x08029ee0) */
/* WARNING: Removing unreachable block (ram,0x08029d4a) */
/* WARNING: Removing unreachable block (ram,0x08029d64) */
/* WARNING: Removing unreachable block (ram,0x08029dd0) */
/* WARNING: Removing unreachable block (ram,0x08029d04) */
/* WARNING: Removing unreachable block (ram,0x08029d0c) */
/* WARNING: Removing unreachable block (ram,0x08029d16) */
/* WARNING: Removing unreachable block (ram,0x08029d1a) */
/* WARNING: Removing unreachable block (ram,0x0802a0fc) */
/* WARNING: Removing unreachable block (ram,0x08029c1c) */
/* WARNING: Removing unreachable block (ram,0x0802a158) */
/* WARNING: Removing unreachable block (ram,0x0802a16e) */
/* WARNING: Removing unreachable block (ram,0x0802a18e) */
/* WARNING: Removing unreachable block (ram,0x0802a1a6) */
/* WARNING: Removing unreachable block (ram,0x0802a1b6) */
/* WARNING: Removing unreachable block (ram,0x0802a278) */
/* WARNING: Removing unreachable block (ram,0x0802a39a) */
/* WARNING: Removing unreachable block (ram,0x0802a3a8) */
/* WARNING: Removing unreachable block (ram,0x0802a410) */
/* WARNING: Removing unreachable block (ram,0x0802a286) */
/* WARNING: Removing unreachable block (ram,0x0802a294) */
/* WARNING: Removing unreachable block (ram,0x0802a2fa) */
/* WARNING: Removing unreachable block (ram,0x0802a1f0) */
/* WARNING: Removing unreachable block (ram,0x0802a2fc) */
/* WARNING: Removing unreachable block (ram,0x0802a382) */
/* WARNING: Removing unreachable block (ram,0x0802a308) */
/* WARNING: Removing unreachable block (ram,0x0802a38a) */
/* WARNING: Removing unreachable block (ram,0x0802a390) */
/* WARNING: Removing unreachable block (ram,0x0802a312) */
/* WARNING: Removing unreachable block (ram,0x0802a316) */
/* WARNING: Removing unreachable block (ram,0x0802a322) */
/* WARNING: Removing unreachable block (ram,0x0802a324) */
/* WARNING: Removing unreachable block (ram,0x0802a1f6) */
/* WARNING: Removing unreachable block (ram,0x0802a200) */
/* WARNING: Removing unreachable block (ram,0x0802a218) */
/* WARNING: Removing unreachable block (ram,0x0802a21a) */
/* WARNING: Removing unreachable block (ram,0x0802a276) */
/* WARNING: Removing unreachable block (ram,0x0802a184) */
/* WARNING: Removing unreachable block (ram,0x0802a414) */
/* WARNING: Removing unreachable block (ram,0x0802a438) */
/* WARNING: Removing unreachable block (ram,0x0802a444) */
/* WARNING: Removing unreachable block (ram,0x0802a450) */
/* WARNING: Removing unreachable block (ram,0x0802a45c) */
/* WARNING: Removing unreachable block (ram,0x0802a466) */
/* WARNING: Removing unreachable block (ram,0x0802a15c) */
/* WARNING: Removing unreachable block (ram,0x0802a468) */
/* WARNING: Removing unreachable block (ram,0x0802a106) */
/* WARNING: Removing unreachable block (ram,0x0802a128) */
/* WARNING: Removing unreachable block (ram,0x0802a134) */
/* WARNING: Removing unreachable block (ram,0x0802a140) */
/* WARNING: Removing unreachable block (ram,0x0802a14c) */
/* WARNING: Removing unreachable block (ram,0x0802a156) */
/* WARNING: Removing unreachable block (ram,0x08029c4c) */
/* WARNING: Removing unreachable block (ram,0x08029b68) */
/* WARNING: Removing unreachable block (ram,0x08029b90) */
/* WARNING: Removing unreachable block (ram,0x08029b9c) */
/* WARNING: Removing unreachable block (ram,0x08029ba8) */
/* WARNING: Removing unreachable block (ram,0x08029bb4) */
/* WARNING: Removing unreachable block (ram,0x08029bbe) */
/* WARNING: Removing unreachable block (ram,0x08029a08) */
/* WARNING: Removing unreachable block (ram,0x08029a1c) */
/* WARNING: Removing unreachable block (ram,0x0802a46c) */
/* WARNING: Removing unreachable block (ram,0x0802a484) */
/* WARNING: Removing unreachable block (ram,0x0802a4ba) */
/* WARNING: Removing unreachable block (ram,0x0802a498) */
/* WARNING: Removing unreachable block (ram,0x0802a4a4) */
/* WARNING: Removing unreachable block (ram,0x0802a4ae) */
/* WARNING: Removing unreachable block (ram,0x0802a4c0) */
/* WARNING: Removing unreachable block (ram,0x0802a4c2) */
/* WARNING: Removing unreachable block (ram,0x0802a4e6) */
/* WARNING: Removing unreachable block (ram,0x0802a4c6) */
/* WARNING: Removing unreachable block (ram,0x0802a4d0) */
/* WARNING: Removing unreachable block (ram,0x0802a4da) */
/* WARNING: Removing unreachable block (ram,0x0802a4ec) */
/* WARNING: Removing unreachable block (ram,0x0802a5ce) */
/* WARNING: Removing unreachable block (ram,0x0802a5d0) */
/* WARNING: Removing unreachable block (ram,0x0802a5d2) */
/* WARNING: Removing unreachable block (ram,0x0802a668) */
/* WARNING: Removing unreachable block (ram,0x0802a672) */
/* WARNING: Removing unreachable block (ram,0x0802a67c) */
/* WARNING: Removing unreachable block (ram,0x0802a686) */
/* WARNING: Removing unreachable block (ram,0x0802a690) */
/* WARNING: Removing unreachable block (ram,0x0802a844) */
/* WARNING: Removing unreachable block (ram,0x0802a84a) */
/* WARNING: Removing unreachable block (ram,0x0802a850) */
/* WARNING: Removing unreachable block (ram,0x0802a856) */
/* WARNING: Removing unreachable block (ram,0x0802a858) */
/* WARNING: Removing unreachable block (ram,0x0802a85e) */
/* WARNING: Removing unreachable block (ram,0x0802a868) */
/* WARNING: Removing unreachable block (ram,0x0802a86e) */
/* WARNING: Removing unreachable block (ram,0x0802a874) */
/* WARNING: Removing unreachable block (ram,0x0802a87a) */
/* WARNING: Removing unreachable block (ram,0x0802a87c) */
/* WARNING: Removing unreachable block (ram,0x0802a882) */
/* WARNING: Removing unreachable block (ram,0x0802ae0e) */
/* WARNING: Removing unreachable block (ram,0x0802ae14) */
/* WARNING: Removing unreachable block (ram,0x0802ae1a) */
/* WARNING: Removing unreachable block (ram,0x0802af48) */
/* WARNING: Removing unreachable block (ram,0x0802af56) */
/* WARNING: Removing unreachable block (ram,0x0802af60) */
/* WARNING: Removing unreachable block (ram,0x0802af64) */
/* WARNING: Removing unreachable block (ram,0x0802af6a) */
/* WARNING: Removing unreachable block (ram,0x0802afa2) */
/* WARNING: Removing unreachable block (ram,0x0802afaa) */
/* WARNING: Removing unreachable block (ram,0x0802afac) */
/* WARNING: Removing unreachable block (ram,0x0802af80) */
/* WARNING: Removing unreachable block (ram,0x0802af84) */
/* WARNING: Removing unreachable block (ram,0x0802af98) */
/* WARNING: Removing unreachable block (ram,0x0802af9a) */
/* WARNING: Removing unreachable block (ram,0x0802af9e) */
/* WARNING: Removing unreachable block (ram,0x0802afb0) */
/* WARNING: Removing unreachable block (ram,0x0802afe6) */
/* WARNING: Removing unreachable block (ram,0x0802afe8) */
/* WARNING: Removing unreachable block (ram,0x0802afea) */
/* WARNING: Removing unreachable block (ram,0x0802b022) */
/* WARNING: Removing unreachable block (ram,0x0802b04c) */
/* WARNING: Removing unreachable block (ram,0x0802b028) */
/* WARNING: Removing unreachable block (ram,0x0802b064) */
/* WARNING: Removing unreachable block (ram,0x0802b070) */
/* WARNING: Removing unreachable block (ram,0x0802b07a) */
/* WARNING: Removing unreachable block (ram,0x0802b084) */
/* WARNING: Removing unreachable block (ram,0x0802b08e) */
/* WARNING: Removing unreachable block (ram,0x0802b098) */
/* WARNING: Removing unreachable block (ram,0x0802b014) */
/* WARNING: Removing unreachable block (ram,0x0802b0a2) */
/* WARNING: Removing unreachable block (ram,0x0802b0a8) */
/* WARNING: Removing unreachable block (ram,0x0802b0ae) */
/* WARNING: Removing unreachable block (ram,0x0802b0b4) */
/* WARNING: Removing unreachable block (ram,0x0802b09c) */
/* WARNING: Removing unreachable block (ram,0x0802b0b6) */
/* WARNING: Removing unreachable block (ram,0x0802b0dc) */
/* WARNING: Removing unreachable block (ram,0x0802b0e6) */
/* WARNING: Removing unreachable block (ram,0x0802b0f0) */
/* WARNING: Removing unreachable block (ram,0x0802b0fa) */
/* WARNING: Removing unreachable block (ram,0x0802b104) */
/* WARNING: Removing unreachable block (ram,0x0802b110) */
/* WARNING: Removing unreachable block (ram,0x0802b116) */
/* WARNING: Removing unreachable block (ram,0x0802b11c) */
/* WARNING: Removing unreachable block (ram,0x0802b122) */
/* WARNING: Removing unreachable block (ram,0x0802b124) */
/* WARNING: Removing unreachable block (ram,0x0802b12a) */
/* WARNING: Removing unreachable block (ram,0x0802b1ec) */
/* WARNING: Removing unreachable block (ram,0x0802b1ee) */
/* WARNING: Removing unreachable block (ram,0x0802b1fa) */
/* WARNING: Removing unreachable block (ram,0x0802b1fc) */
/* WARNING: Removing unreachable block (ram,0x0802b37a) */
/* WARNING: Removing unreachable block (ram,0x0802b37e) */
/* WARNING: Removing unreachable block (ram,0x0802b382) */
/* WARNING: Removing unreachable block (ram,0x0802b38c) */
/* WARNING: Removing unreachable block (ram,0x0802b238) */
/* WARNING: Removing unreachable block (ram,0x0802b24c) */
/* WARNING: Removing unreachable block (ram,0x0802b258) */
/* WARNING: Removing unreachable block (ram,0x0802b262) */
/* WARNING: Removing unreachable block (ram,0x0802b26a) */
/* WARNING: Removing unreachable block (ram,0x0802b38e) */
/* WARNING: Removing unreachable block (ram,0x0802b392) */
/* WARNING: Removing unreachable block (ram,0x0802b396) */
/* WARNING: Removing unreachable block (ram,0x0802b3a0) */
/* WARNING: Removing unreachable block (ram,0x0802b276) */
/* WARNING: Removing unreachable block (ram,0x0802b27a) */
/* WARNING: Removing unreachable block (ram,0x0802b286) */
/* WARNING: Removing unreachable block (ram,0x0802b290) */
/* WARNING: Removing unreachable block (ram,0x0802b298) */
/* WARNING: Removing unreachable block (ram,0x0802b2be) */
/* WARNING: Removing unreachable block (ram,0x0802b2c6) */
/* WARNING: Removing unreachable block (ram,0x0802b2ca) */
/* WARNING: Removing unreachable block (ram,0x0802b3b6) */
/* WARNING: Removing unreachable block (ram,0x0802b3c0) */
/* WARNING: Removing unreachable block (ram,0x0802b3c4) */
/* WARNING: Removing unreachable block (ram,0x0802b3c8) */
/* WARNING: Removing unreachable block (ram,0x0802b3d0) */
/* WARNING: Removing unreachable block (ram,0x0802b2e2) */
/* WARNING: Removing unreachable block (ram,0x0802b3e6) */
/* WARNING: Removing unreachable block (ram,0x0802b2ea) */
/* WARNING: Removing unreachable block (ram,0x0802b43e) */
/* WARNING: Removing unreachable block (ram,0x0802b442) */
/* WARNING: Removing unreachable block (ram,0x0802b446) */
/* WARNING: Removing unreachable block (ram,0x0802b450) */
/* WARNING: Removing unreachable block (ram,0x0802b2f0) */
/* WARNING: Removing unreachable block (ram,0x0802b2f6) */
/* WARNING: Removing unreachable block (ram,0x0802b2f8) */
/* WARNING: Removing unreachable block (ram,0x0802b2fc) */
/* WARNING: Removing unreachable block (ram,0x0802b2fe) */
/* WARNING: Removing unreachable block (ram,0x0802b304) */
/* WARNING: Removing unreachable block (ram,0x0802b3d2) */
/* WARNING: Removing unreachable block (ram,0x0802b3d6) */
/* WARNING: Removing unreachable block (ram,0x0802b3da) */
/* WARNING: Removing unreachable block (ram,0x0802b3e4) */
/* WARNING: Removing unreachable block (ram,0x0802b324) */
/* WARNING: Removing unreachable block (ram,0x0802b3a2) */
/* WARNING: Removing unreachable block (ram,0x0802b3a6) */
/* WARNING: Removing unreachable block (ram,0x0802b3aa) */
/* WARNING: Removing unreachable block (ram,0x0802b3b4) */
/* WARNING: Removing unreachable block (ram,0x0802b328) */
/* WARNING: Removing unreachable block (ram,0x0802b620) */
/* WARNING: Removing unreachable block (ram,0x0802b32e) */
/* WARNING: Removing unreachable block (ram,0x0802b332) */
/* WARNING: Removing unreachable block (ram,0x0802b336) */
/* WARNING: Removing unreachable block (ram,0x0802b368) */
/* WARNING: Removing unreachable block (ram,0x0802b36c) */
/* WARNING: Removing unreachable block (ram,0x0802b370) */
/* WARNING: Removing unreachable block (ram,0x0802b378) */
/* WARNING: Removing unreachable block (ram,0x0802b452) */
/* WARNING: Removing unreachable block (ram,0x0802b45a) */
/* WARNING: Removing unreachable block (ram,0x0802b45e) */
/* WARNING: Removing unreachable block (ram,0x0802b462) */
/* WARNING: Removing unreachable block (ram,0x0802b46c) */
/* WARNING: Removing unreachable block (ram,0x0802b46e) */
/* WARNING: Removing unreachable block (ram,0x0802b4b2) */
/* WARNING: Removing unreachable block (ram,0x0802b4b4) */
/* WARNING: Removing unreachable block (ram,0x0802b506) */
/* WARNING: Removing unreachable block (ram,0x0802b4c6) */
/* WARNING: Removing unreachable block (ram,0x0802b50a) */
/* WARNING: Removing unreachable block (ram,0x0802b4da) */
/* WARNING: Removing unreachable block (ram,0x0802b4ee) */
/* WARNING: Removing unreachable block (ram,0x0802b502) */
/* WARNING: Removing unreachable block (ram,0x0802b50c) */
/* WARNING: Removing unreachable block (ram,0x0802b512) */
/* WARNING: Removing unreachable block (ram,0x0802b59e) */
/* WARNING: Removing unreachable block (ram,0x0802b632) */
/* WARNING: Removing unreachable block (ram,0x0802b636) */
/* WARNING: Removing unreachable block (ram,0x0802b63a) */
/* WARNING: Removing unreachable block (ram,0x0802b644) */
/* WARNING: Removing unreachable block (ram,0x0802b5ce) */
/* WARNING: Removing unreachable block (ram,0x0802b5e0) */
/* WARNING: Removing unreachable block (ram,0x0802b5e4) */
/* WARNING: Removing unreachable block (ram,0x0802b57c) */
/* WARNING: Removing unreachable block (ram,0x0802b5f0) */
/* WARNING: Removing unreachable block (ram,0x0802b5fa) */
/* WARNING: Removing unreachable block (ram,0x0802b5fe) */
/* WARNING: Removing unreachable block (ram,0x0802b60c) */
/* WARNING: Removing unreachable block (ram,0x0802b61a) */
/* WARNING: Removing unreachable block (ram,0x0802b60e) */
/* WARNING: Removing unreachable block (ram,0x0802b612) */
/* WARNING: Removing unreachable block (ram,0x0802b616) */
/* WARNING: Removing unreachable block (ram,0x0802b58a) */
/* WARNING: Removing unreachable block (ram,0x0802b58e) */
/* WARNING: Removing unreachable block (ram,0x0802b592) */
/* WARNING: Removing unreachable block (ram,0x0802b59c) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* Likely main(): clocks, DMA/ADC/USB/UI init, then creates FreeRTOS objects.
   Tasks: display (prio 2, 512 words), key (prio 4, 128 words), osc (prio 1, 320 words).
   Timers: Timer1 10 ms key scan/housekeeping, Timer2 1000 ms periodic. */

void main(void)

{
  uint uVar1;
  
  enableIRQinterrupts();
  do {
    if (0x7fffffff < (_DAT_40021000 | 1) << 0x1e) break;
  } while (-1 < (int)((_DAT_40021000 | 1) << 0x1e));
  do {
    if ((((_DAT_40021004 & 0xc) == 0) || ((_DAT_40021004 & 0xc) == 0)) ||
       ((_DAT_40021004 & 0xc) == 0)) break;
  } while ((_DAT_40021004 & 0xc) != 0);
  do {
    uVar1 = 0;
    while ((((uVar1 >> 0xc < 3 && ((_DAT_40021000 & 0x20000) == 0)) &&
            ((uVar1 < 0x2fff && (((_DAT_40021000 & 0x20000) == 0 && (uVar1 < 0x2ffe)))))) &&
           ((_DAT_40021000 & 0x20000) == 0))) {
      if ((0x2ffc < uVar1) || (uVar1 = uVar1 + 4, (_DAT_40021000 & 0x20000) != 0)) break;
    }
  } while (-1 < (int)((_DAT_40021000 & 0xfef2ffff | 0x10001) << 0xe));
  uVar1 = _DAT_40021000 & 0xfef2ffff | 0x1010001;
  do {
    if (0x7fffffff < uVar1 << 6) break;
  } while (-1 < (int)(uVar1 << 6));
  do {
  } while( true );
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== FUN_08007654 @ 08007654 size=76 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
int FUN_08007654(uint *param_1,uint *param_2,uint param_3)

{
  uint *puVar1;
  uint *puVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  char in_CY;
  
  while (in_CY != '\0') {
    uVar5 = *param_1;
    param_1 = param_1 + 1;
    uVar3 = *param_2;
    param_2 = param_2 + 1;
    param_3 = param_3 - 4;
    if (uVar5 != uVar3) {
      if ((uVar3 << 0x18 | (uVar3 >> 8 & 0xff) << 0x10 | (uVar3 >> 0x10 & 0xff) << 8 | uVar3 >> 0x18
          ) < (uVar5 << 0x18 | (uVar5 >> 8 & 0xff) << 0x10 | (uVar5 >> 0x10 & 0xff) << 8 |
              uVar5 >> 0x18)) {
        return 1;
      }
      return -1;
    }
    in_CY = 3 < param_3;
  }
  if (param_3 == 0) {
    return 0;
  }
  if ((param_3 & 1) == 0) goto LAB_08007680;
  param_3 = param_3 + 1;
  puVar1 = param_1;
  puVar2 = param_2;
  while( true ) {
    param_1 = (uint *)((int)puVar1 + 1);
    param_2 = (uint *)((int)puVar2 + 1);
    iVar4 = (uint)(byte)*puVar1 - (uint)(byte)*puVar2;
    if (iVar4 != 0) {
      return iVar4;
    }
    param_3 = param_3 - 2;
    if (param_3 == 0) break;
LAB_08007680:
    puVar1 = (uint *)((int)param_1 + 1);
    puVar2 = (uint *)((int)param_2 + 1);
    iVar4 = (uint)(byte)*param_1 - (uint)(byte)*param_2;
    if (iVar4 != 0) {
      return iVar4;
    }
  }
  return 0;
}

 (GhidraScript)  
INFO  DecompileAt.java>  (GhidraScript)  
INFO  DecompileAt.java> /* ===== key_handler_02 @ 0800af00 size=496 ===== */ (GhidraScript)  
INFO  DecompileAt.java> 
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void key_handler_02(void)

{
  undefined4 local_18;
  undefined4 local_14;
  
  switch(DAT_200003bc) {
  case 2:
    DAT_20000292 = DAT_200000f4;
    _DAT_20000293 = _DAT_200000e9;
    if (DAT_200000f5 == '\0') {
      DAT_200000f5 = '\x01';
      FUN_08015b64();
      if (DAT_200000ec == '\x02') {
        DAT_20001ebe = 3;
        xQueueGenericSend(_queue_display_events,&DAT_20001ebe,0xffffffff);
      }
    }
    else {
      DAT_200000f5 = '\0';
      if (0x11 < DAT_200000f4) {
        _DAT_40000800 = _DAT_40000800 & 0xfffffffe;
        DAT_20000284 = 1;
      }
    }
    DAT_20001ebe = 2;
    goto LAB_0800b0ee;
  case 3:
    DAT_200002e0 = DAT_200002e0 == '\0';
    _DAT_40021010 = _DAT_40021010 & 0xdfffffff;
    _DAT_4002101c = _DAT_4002101c | 0x20000000;
    _DAT_40021018 = _DAT_40021018 | 4;
    local_14 = 0x1030400;
    local_18 = 0x20;
    GPIO_Init(0x40010800,&local_18);
    _DAT_40007400 = _DAT_40007400 & 0xef3fffff | 0x3f0000;
    _DAT_40007414 = _DAT_40007414 & 0xfffff000 | 0xf46;
    _DAT_40007404 = _DAT_40007404 | 2;
    FUN_0801b8dc();
    FUN_0801b80c();
    DAT_20001ebe = 8;
    xQueueGenericSend(_queue_display_events,&DAT_20001ebe,0xffffffff);
    DAT_20001ebe = 0x18;
    xQueueGenericSend(_queue_display_events,&DAT_20001ebe,0xffffffff);
    DAT_20001ebe = 0x19;
    goto LAB_0800b0ee;
  default:
    return;
  case 6:
    if (DAT_200002a9 != '\0') {
      return;
    }
    break;
  case 9:
    if (DAT_200003bd != '\x03') {
      return;
    }
    if (DAT_200002a9 != '\0') {
      return;
    }
    if (DAT_200002a7 == '\0') {
      return;
    }
    if (((((((DAT_2000029f == '\0' && DAT_200002a0 == '\0') && DAT_200002a1 == '\0') &&
           DAT_200002a2 == '\0') && DAT_200002a3 == '\0') && DAT_200002a4 == '\0') &&
        DAT_200002a5 == '\0') && DAT_200002a6 == '\0') {
      return;
    }
  }
  DAT_200002a9 = '\x02';
  DAT_20001ebe = 0x2a;
LAB_0800b0ee:
  xQueueGenericSend(_queue_display_events,&DAT_20001ebe,0xffffffff);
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
INFO  REPORT: Save succeeded for processed file: /APP_DSO-510_V2.0.5_250114.bin (HeadlessAnalyzer)  
