from PIL import Image
import numpy as np

asphalt = Image.open("scripts/in/diffuse.jpg").convert("RGB")
arr = np.asarray(asphalt, dtype=np.float32) / 255.0

paint = np.array([1, 1, 1], dtype=np.float32)
strength = 0.9

out = arr + (paint - arr) * strength

Image.fromarray((np.clip(out, 0.0, 1.0) * 255).astype(np.uint8)).save("scripts/out/diffuse.jpg")