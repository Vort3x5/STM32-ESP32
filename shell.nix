{ pkgs ? import <nixpkgs> { config.allowUnfree = true; } }:

pkgs.mkShell {
  buildInputs = with pkgs; [
    arduino-ide
    platformio
    stm32cubemx
	gcc-arm-embedded
	stlink

    (python3.withPackages (ps: with ps; [
      pip
      setuptools
    ]))
  ];

  shellHook = ''
    if [ ! -d ".venv" ]; then
      python -m venv .venv
    fi
    
    source .venv/bin/activate
    pip install -U pip
    
    # Install stm32pio
    pip install stm32pio

	export STM32CUBEMX_PATH=$(which stm32cubemx)
    
    echo "✅ Ready!"
    echo "Available: arduino-ide, platformio, stm32pio"
    echo "cubemx bin path stored in STM32CUBEMX_PATH variable"
	fish
  '';
}
