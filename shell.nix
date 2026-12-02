{ pkgs ? import <nixpkgs> {} }:
pkgs.mkShell {
  packages = with pkgs; [
    gnumake
    gcc
    limine
    xorriso
    qemu
    git
  ];
}
