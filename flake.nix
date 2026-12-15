{
  description = "Reverse-engineering environment for the DSO-510 / FNIRSI handheld oscilloscope firmware";

  inputs = {
    # Pinned NixOS unstable revision so the shell is reproducible and mostly
    # available from cache.nixos.org.
    nixpkgs.url = "github:NixOS/nixpkgs/e713fda5ec9fad59317d86214b1ee646a11896ea";
  };

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in
    {
      devShells = forAllSystems (system:
        let
          pkgs = import nixpkgs { inherit system; };
          inherit (pkgs) lib;

          # Base Python package set used by all shells.
          basePython = ps: with ps; [
            capstone          # disassembly
            keystone-engine   # assembly
            unicorn           # CPU emulation
            pwntools          # ELF parsing, ROP, pwn tooling
            pyelftools        # ELF parsing
            lief              # binary format parsing
            cmsis-svd         # ARM SVD peripheral descriptions
            intelhex          # Intel HEX parsing
            pyusb             # USB device access
            pyserial          # scope CSV capture over USART1
            z3-solver         # SMT solver
            sympy             # symbolic math
            pillow            # image extraction (JPEG/BMP UI assets)
            numpy
            scipy
            matplotlib
          ];

          python = pkgs.python3.withPackages basePython;

          # Extra Python packages only needed by the "full" shell.
          pythonFull = pkgs.python3.withPackages (ps:
            basePython ps ++ (with ps; [
              pyghidra
              angr
              ropper
              pysmt
            ]));

          # Tools that are useful for any raw ARM Cortex-M firmware image.
          # Takes the Python interpreter so the minimal/full shells can swap it.
          core = pythonPkgs: with pkgs; [
            # identification / extraction
            binwalk
            unblob
            file
            xxd
            hexdump
            unzip
            p7zip
            zstd
            xz
            bzip2
            gzip
            srecord
            dtc
            squashfs-tools
            jefferson
            ubi_reader
            sasquatch

            # disassembly / decompilation / debugging
            radare2
            rizin
            ghidra
            gcc-arm-embedded           # arm-none-eabi-gcc, objdump, gdb, ...
            gdb
            qemu

            # on-target / logic-analyzer tooling
            openocd
            stlink
            dfu-util
            pyocd
            probe-rs-tools
            sigrok-cli

            # image / data inspection
            imagemagick

            # scripting / build (host gcc: `make preview` in custom-fw)
            pythonPkgs
            gnumake
            gcc

            # shell quality of life
            git
            ripgrep
            fd
            jq
            tree
            less
            tmux
            curl
            wget
            cacert
          ];

          gui = with pkgs; [
            cutter       # rizin GUI
            imhex        # hex editor with binary patterns
            pulseview    # sigrok GUI
          ];

          mkShell = name: packages: pkgs.mkShell {
            inherit name;
            buildInputs = packages;

            shellHook = ''
              # These are intentionally unconditionally set: a stale value inherited
              # from an older shell must not silently make analysis use 0x08000000.
              export FW="$PWD/firmware/stock/APP_DSO-510_V2.0.5_250114.bin"
              export FW_BASE="0x08007000"
              export FW_LOAD_ADDR="0x08007000"
              export FW_VECTOR_SIZE="0x184"
              export SSL_CERT_FILE="${pkgs.cacert}/etc/ssl/certs/ca-bundle.crt"

              echo ""
              echo "DSO-510 reverse-engineering shell"
              echo "  firmware : $FW"
              echo "  app base : $FW_LOAD_ADDR (bootloader at 0x08000000 is NOT in this file)"
              echo "  vectors  : $FW_VECTOR_SIZE bytes / 97 entries"
              echo "  notes    : see docs/REVERSE_ENGINEERING.md"
              echo ""
            '';
          };
        in
        {
          # Day-to-day shell: static analysis + GUI + hardware tools.
          default = mkShell "dso510-re" ((core python) ++ gui);

          # Smaller shell for headless/CI use.
          minimal = mkShell "dso510-re-minimal" (core python);

          # Everything, including symbolic execution and Ghidra Python bindings.
          full = mkShell "dso510-re-full" ((core pythonFull) ++ gui);
        });

      formatter = forAllSystems (system:
        let pkgs = import nixpkgs { inherit system; };
        in pkgs.nixpkgs-fmt);

      packages = forAllSystems (system:
        let
          pkgs = import nixpkgs { inherit system; };
        in {
          # Build the custom firmware: `nix build .#custom-fw`
          custom-fw = pkgs.stdenv.mkDerivation {
            pname = "dso510-custom-fw";
            version = "0.1.0";
            src = ./custom-fw;
            nativeBuildInputs = [ pkgs.gnumake pkgs.gcc-arm-embedded ];
            dontPatchELF = true;
            buildPhase = ''
              make clean
              make
            '';
            installPhase = ''
              install -Dm644 build/dso510-custom.bin $out/dso510-custom.bin
              install -Dm644 build/dso510-custom.elf $out/dso510-custom.elf
              install -Dm644 build/dso510-custom.hex $out/dso510-custom.hex
            '';
          };

          # Convenience wrapper: `nix run .#ghidra-import -- <firmware> [project]`
          ghidra-import = pkgs.writeShellApplication {
            name = "ghidra-import";
            runtimeInputs = [ pkgs.ghidra pkgs.coreutils ];
            text = ''
              set -euo pipefail

              FW="''${1:-firmware/stock/APP_DSO-510_V2.0.5_250114.bin}"
              PROJ="''${2:-dso510-ghidra}"

              if [ ! -f "$FW" ]; then
                echo "firmware not found: $FW" >&2
                exit 1
              fi
              FW="$(realpath "$FW")"
              mkdir -p "$PWD/tools/ghidra/projects"

              # `ghidra-analyzeHeadless` is installed by the nixpkgs ghidra package.
              exec ghidra-analyzeHeadless \
                "$PWD/tools/ghidra/projects" "$PROJ" \
                -import "$FW" \
                -processor "ARM:LE:32:Cortex" \
                -loader BinaryLoader \
                -loader-baseAddr 0x08007000
            '';
          };
        });
    };
}
