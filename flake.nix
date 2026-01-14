{
  description = "Flake shell";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";
    flake-parts.url = "github:hercules-ci/flake-parts";
  };

  outputs =
    inputs@{ flake-parts, nixpkgs, ... }:
    flake-parts.lib.mkFlake { inherit inputs; } {
      systems = nixpkgs.lib.platforms.all;

      perSystem =
        { pkgs, ... }:
        {
          devShells.default = pkgs.mkShell {
            packages = [
              pkgs.llvmPackages_21.libcxxClang
              pkgs.python312Packages.venvShellHook
            ];
            venvDir = "venv";
          };

          packages.default = pkgs.stdenv.mkDerivation {
            pname = "default";
            version = "0.1.0";
            hardeningDisable = [ "all" ];

            src = ./.;

            buildInputs = [
              pkgs.python312
              pkgs.python312Packages.setuptools
            ];

            MACOSX_DEPLOYMENT_TARGET = "11.0";

            buildPhase = ''
              env

              sleep 3
              exit 1
            '';

          };

        };
    };
}
