{
  description = "Standalone PrismLauncher UI preview";

  inputs.nixpkgs.url = "https://channels.nixos.org/nixos-unstable/nixexprs.tar.xz";

  outputs = { self, nixpkgs }:
    let
      lib = nixpkgs.lib;
      systems = lib.systems.flakeExposed;
      forAllSystems = lib.genAttrs systems;
      pkgsFor = forAllSystems (system: nixpkgs.legacyPackages.${system});
    in {
      devShells = forAllSystems (system:
        let
          pkgs = pkgsFor.${system};
          qtPluginPath = "${pkgs.qt6.qtbase}/${pkgs.qt6.qtbase.qtPluginPrefix}";
        in {
          default = pkgs.mkShell {
            packages = [
              # Use direct Qt packages because qt6.full was removed from nixpkgs.
              pkgs.qt6.qtbase
              pkgs.qt6.qttools
              pkgs.cmake
              pkgs.ninja
            ];

            shellHook = ''
              export QT_PLUGIN_PATH="${qtPluginPath}''${QT_PLUGIN_PATH:+:''${QT_PLUGIN_PATH}}"
              export QT_QPA_PLATFORM_PLUGIN_PATH="${qtPluginPath}/platforms"
            '';
          };
        });
    };
}
