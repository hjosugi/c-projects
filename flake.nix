{
  description = "C17 and OpenMP development shell";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.11";

  outputs =
    { nixpkgs, ... }:
    let
      linuxSystems = [
        "x86_64-linux"
        "aarch64-linux"
      ];
    in
    {
      devShells = nixpkgs.lib.genAttrs linuxSystems (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          llvm = pkgs.llvmPackages;
        in
        {
          default = (pkgs.mkShell.override { stdenv = llvm.stdenv; }) {
            # Let CMake choose the optimization level, including an unoptimized Debug build.
            hardeningDisable = [
              "fortify"
              "fortify3"
            ];
            packages = [
              pkgs.cmake
              pkgs.ninja
              pkgs.clang-tools
              llvm.lldb
            ];
            buildInputs = [ llvm.openmp ];
          };
        }
      );
    };
}
