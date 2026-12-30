from pathlib import Path
import subprocess,sys
for script in ('ncheck.py','kcheck.py'):
 subprocess.run([sys.executable,'-B',Path(__file__).parent/script],check=True)
