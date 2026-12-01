{
  description = "Build tools for the uConsole keyboard firmware";
  inputs.nixpkgs.url = "https://channels.nixos.org/nixos-25.11/nixexprs.tar.xz";

  outputs = { nixpkgs, ... }: {
    devShells = nixpkgs.lib.genAttrs [ "aarch64-linux" "x86_64-linux" ] (system:
      let
        pkgs = nixpkgs.legacyPackages.${system};
      in {
        default = pkgs.mkShell {
          packages = with pkgs; [
            bash git cmake ninja dtc gcc-arm-embedded gperf
            (python3.withPackages (p: with p; [
              west pyyaml pykwalify packaging pyelftools intelhex
              canopen anytree colorama
            ]))
          ];
        };
      });
  };
}
