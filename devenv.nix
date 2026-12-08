{ pkgs, lib, config, ... }:

let
  cfg = config.emu;

  # Conan options matching the enabled parts of the environment.
  conanDefaultFlags = lib.concatStringsSep " " (
    lib.optional cfg.python "--options '&:python=True'"
    ++ lib.optional cfg.cuda "--options '&:cuda=True'"
    # The b2 binary from conancenter needs /lib64/ld-linux-x86-64.so.2, which
    # the container does not have.
    # TODO: consider using b2 from nixpkgs and set "[platform_requires] b2/*" in conan profile
    ++ lib.optional config.container.isBuilding "--build 'b2/*'"
  );

  python = pkgs.python3.withPackages (ps:
    [ ps.numpy ] ++ lib.optional cfg.cuda ps.cupy
  );
in
{
  # Optional parts of the environment. Enable them per invocation with
  # `devenv --profile <name> shell`, or permanently in `devenv.local.nix`.
  options.emu = {
    compiler = lib.mkOption {
      type = lib.types.enum [ "gcc" "clang" "system" ];
      default = "gcc";
      description = "C++ toolchain provided by the shell. `system` provides none and leaves the host compiler in use.";
    };
    python = lib.mkEnableOption "Python and numpy, for the `python` conan option";
    cuda = lib.mkEnableOption "the CUDA toolkit, for the `cuda` conan option";
  };

  config = {
    profiles = {
      clang.module.emu.compiler = "clang";
      system.module.emu.compiler = "system";
      python.module.emu.python = true;
      cuda.module.emu.cuda = true;
    };

    # The stdenv puts its compiler in PATH and exports CC and CXX. `stdenvNoCC`
    # does neither, so the compiler is looked up on the host.
    stdenv = {
      gcc = pkgs.stdenv;
      clang = pkgs.clangStdenv;
      system = pkgs.stdenvNoCC;
    }.${cfg.compiler};

    packages = [
      pkgs.cmake
      pkgs.ninja
      pkgs.conan
      # clangd, clang-tidy and clang-format
      pkgs.clang-tools
    ] ++ lib.optional cfg.cuda pkgs.cudaPackages.cudatoolkit;

    # Generates `.devcontainer/devcontainer.json`, which runs this environment inside a container.
    devcontainer.enable = true;

    languages.python = lib.mkIf cfg.python {
      enable = true;
      package = python;
    };

    env = lib.mkIf cfg.cuda {
      CUDA_PATH = "${pkgs.cudaPackages.cudatoolkit}";
    };

    # Project commands, on PATH inside the shell.
    # The conan commands receive the `python` and `cuda` options when the matching
    # part of the environment is enabled. Presets are the ones conan generates,
    # e.g. `conan-release` or `conan-debug`.
    scripts = lib.mapAttrs (_: s: s // {
      exec = ''
        set -euo pipefail
        cd "$DEVENV_ROOT"
      '' + s.exec;
    }) {
      emu-install = {
        description = "Create the conan package: emu-install [conan args]";
        exec = ''
          # A forgotten editable package would shadow the created one.
          conan editable remove .
          conan create . -b missing ${conanDefaultFlags} "$@"
        '';
      };
      emu-dev = {
        description = "Register emu as editable, then configure and build: emu-dev [conan args]";
        exec = ''
          conan editable add .
          conan build . -b missing ${conanDefaultFlags} "$@"
        '';
      };
      emu-bootstrap = {
        description = "Install dependencies, configure and build for the first time: emu-bootstrap [conan args]";
        exec = ''
          conan build . -b missing ${conanDefaultFlags} "$@"
        '';
      };
      emu-build = {
        description = "Build: emu-build <build preset> [cmake args]";
        exec = ''
          cmake --build --preset "''${1:?missing build preset, e.g. conan-release}" "''${@:2}"
        '';
      };
      emu-test = {
        description = "Run the tests: emu-test <test preset> [ctest args]";
        exec = ''
          ctest --preset "''${1:?missing test preset, e.g. conan-release}" "''${@:2}"
        '';
      };
      emu-clean = {
        description = "Unregister the editable package and remove build outputs";
        exec = ''
          conan editable remove .
          rm -vrf build CMakeUserPresets.json test_package/build test_package/CMakeUserPresets.json
        '';
      };
    };

    enterShell = ''
      echo "EMU dev environment"
      echo "  compiler : $(''${CXX:-c++} --version 2>/dev/null | head -1 | grep . || echo "not found") (${cfg.compiler})"
      echo "  python   : ${if cfg.python then "enabled" else "disabled"}"
      echo "  cuda     : ${if cfg.cuda then "enabled" else "disabled"}"
      echo "  commands : ${lib.concatStringsSep " " (lib.attrNames config.scripts)}"
    '' + lib.optionalString config.container.isBuilding ''
      # The container starts with an empty conan home.
      conan profile detect --exist-ok
      conan remote add cosmic https://gitlab.obspm.fr/api/v4/projects/5071/packages/conan --force
    '' + lib.optionalString (cfg.compiler == "system" && (cfg.python || cfg.cuda)) ''
      echo "warning: the host compiler links against python and cuda libraries built by nix;" >&2
      echo "         this fails if the host glibc or libstdc++ is older than the ones from nixpkgs." >&2
    '';
  };
}
