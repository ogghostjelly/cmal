with import <nixpkgs> {};

stdenv.mkDerivation {
    name = "mal";
    src = ./.;

    nativeBuildInputs = [ pkg-config ];
    buildInputs = [ readline ];

    buildPhase =''
        $CC $(pkg-config --cflags --libs readline) main.c -o main 
    '';
    
    installPhase = ''
        mkdir -p $out/bin
        mv main $out/bin/main
    '';
}