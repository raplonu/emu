{ pkgs, lib, config, inputs, ... }:

{
  packages = [
    pkgs.gcc14
    pkgs.cmake
    pkgs.ninja
    pkgs.conan
    pkgs.uv
    pkgs.zlib
    pkgs.clang-tools
  ];

  languages.python = {
    enable = true;

    package = pkgs.python3.withPackages (ps: [
      ps.numpy
    ]);
    venv.enable = true;

    # uv = {
    #   enable = true;
    #   # sync.enable = true;
    # };
  };

  env.CC  = "${pkgs.gcc14}/bin/gcc";
  env.CXX = "${pkgs.gcc14}/bin/g++";
  # env.LD_LIBRARY_PATH = "${pkgs.zlib}/lib";

  enterShell = ''
    echo "EMU dev environment"
    echo "  compiler : $(g++ --version | head -1)"
    echo "  cmake    : $(cmake --version | head -1)"
    echo "  ninja    : $(ninja --version)"
    echo "  conan    : $(conan --version)"
  '';
}
