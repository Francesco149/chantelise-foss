{
  description = "chantelise-foss — open-source reimplementation of the Chantelise (EasyGameStation) engine (educational RE / preservation)";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };

        # chantelise.exe is a 32-bit Win32 PE (MSVC6, Direct3D 8). The port
        # and the in-process retail host (tools/rhost) both target i686 so they
        # share the original's process bitness and calling conventions.
        mingw32 = pkgs.pkgsCross.mingw32.buildPackages;

        pythonEnv = pkgs.python3.withPackages (ps: with ps; [
          pillow            # screenshots, texture dumps, contact sheets
          numpy             # frame / buffer diffing
          pytest            # tool tests
          construct         # binary-format parsers for format RE
          rich              # nicer CLI output
        ]);

      in {
        devShells.default = pkgs.mkShell {
          name = "chantelise-foss-dev";

          packages = with pkgs; [
            # ── reverse engineering (IDA Pro lives on the Windows box) ─
            radare2
            hexyl
            file
            binutils          # nm, objdump, strings
            icoutils          # wrestool — PE resources

            # ── build toolchain (32-bit Win32 target) ─────────────────
            mingw32.gcc       # i686-w64-mingw32-gcc — produces Win32 PE
            mingw32.binutils
            gcc               # host compiler — the ASan/UBSan unit suite
            gnumake

            # ── media ─────────────────────────────────────────────────
            ffmpeg
            imagemagick

            # ── python ────────────────────────────────────────────────
            pythonEnv

            # ── general dev ───────────────────────────────────────────
            git
            jq
            ripgrep
            fd
          ];

          shellHook = ''
            export CHF_ROOT=$PWD
            export CHF_EPHE="''${CHF_EPHE:-/mnt/ephemeral/chantelise-foss}"
            export MINGW_CC=i686-w64-mingw32-gcc
            if [ -t 1 ]; then
              echo "chantelise-foss dev shell ready"
              echo "  ephemeral: $CHF_EPHE"
              echo "  mingw cc:  $(command -v $MINGW_CC || echo '(missing)')"
            fi
          '';
        };

        # Lean CI shell: cross toolchain + host gcc + make + stdlib python.
        # No game assets are ever needed — the port and tools are pure code.
        devShells.ci = pkgs.mkShell {
          name = "chantelise-foss-ci";
          packages = [
            mingw32.gcc
            mingw32.binutils
            pkgs.gcc
            pkgs.gnumake
            pkgs.python3
            pkgs.coreutils
          ];
        };
      });
}
