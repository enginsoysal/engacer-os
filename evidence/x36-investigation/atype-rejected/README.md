# X36.11 · Rejected rendering of CRT diagnostics

Source 15c17b0453a635f56da89ac72c51955d7d08028f, ESP 1a768e2089e2ada507f72eb12fd6eadf. [Independent screenshots and output](type/README.md) show that the AMD64 static label painted carriage returns and line feeds as question marks. This build failed visual acceptance despite correct redirected stderr, window events and exit codes. [Both original MSI trials](vendor/README.md) reached _controlfp after 103 requests. Neither installed. No observed 1117.

Replay with python -B type/verify.py and python -B vendor/verify.py. The replay verifies the stored failure, including screenshot hashes. Visual inspection is separate.
