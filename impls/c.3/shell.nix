{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
    shellHook = ''
        alias run="./scripts/run"
        alias mk="./scripts/mk"
    '';
}