{
  description = "Heroes of Might and Magic II - Gold 2.1 (Buka) reconstruction";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/64c08a7ca051951c8eae34e3e3cb1e202fe36786";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
      mingw = pkgs.pkgsCross.mingw32;
      # The Ninja targets: the game, the scenario editor, or both.
      programs = {
        game = [ "HMM2PL.exe" ];
        editor = [ "EDT2PL.exe" ];
        all = [ "HMM2PL.exe" "EDT2PL.exe" ];
      };
      programFor = target: locale: fixBugs: mingw.clangStdenv.mkDerivation {
        pname = "homm2-gold-buka-${target}${pkgs.lib.optionalString fixBugs "-fixed"}";
        version = "2.1";
        src = ./.;
        nativeBuildInputs = [
          pkgs.ninja
          pkgs.python3
          pkgs.llvmPackages.llvm
          pkgs.llvmPackages.lld
        ];
        buildInputs = [
          mingw.gccStdenv.cc.cc
          mingw.windows.mcfgthreads
        ];
        NIX_LDFLAGS =
          "-L${mingw.gccStdenv.cc.cc}/i686-w64-mingw32/lib "
          + "-L${mingw.gccStdenv.cc.cc}/lib/gcc/i686-w64-mingw32/"
          + mingw.gccStdenv.cc.cc.version;
        dontConfigure = true;
        buildPhase = ''
          runHook preBuild
          for graph in build.ninja build-en.ninja; do
            test -f "$graph" || continue
            sed -i "s|^cxx = clang++$|cxx = $CXX|" "$graph"
            sed -i "s|--target=i686-w64-windows-gnu ||g" "$graph"
          done
          if test -f build.py; then
            python3 build.py --${locale} --target ${target} \
              ${pkgs.lib.optionalString fixBugs "--fix-bugs"}
          else
            ninja -k 0 ${target}
          fi
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          mkdir -p "$out"
          for program in ${pkgs.lib.concatStringsSep " " programs.${target}}; do
            if test -f build.py; then
              cp "build/${locale}${pkgs.lib.optionalString fixBugs "-fixed"}/$program" "$out/"
            else
              cp "build/$program" "$out/"
            fi
          done
          cp run-game.sh "$out/"
          chmod +x "$out/run-game.sh"
          runHook postInstall
        '';
      };
    in {
      packages.${system} = {
        game = programFor "game" "ru" false;
        game-en = programFor "game" "en" false;
        editor = programFor "editor" "ru" false;
        editor-en = programFor "editor" "en" false;
        all = programFor "all" "ru" false;
        all-en = programFor "all" "en" false;
        # With the fixes of docs/optional-fixes.md.
        all-fixed = programFor "all" "ru" true;
        all-en-fixed = programFor "all" "en" true;
        default = programFor "game" "ru" false;
      };
      devShells.${system}.default = programFor "all" "ru" false;
    };
}
