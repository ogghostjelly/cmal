{ step ? "stepA_mal" }:
with import <nixpkgs> {};

stdenv.mkDerivation {
    name = "mal";
    src = ./.;

    nativeBuildInputs = [ pkg-config ];
    buildInputs = [ readline ];

    buildPhase =''
        $CC $(pkg-config --cflags --libs readline) ${step}.c reader.c types.c config.c heap_string.c intern.c -o ${step} 
    '';
    
    installPhase = ''
        mkdir -p $out/bin
        mv ${step} $out/bin/${step}
    '';
}