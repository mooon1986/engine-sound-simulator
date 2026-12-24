# Vstavi prevedeno jedro (build/motor.wasm) v page.html in zapiše build/index.html.
import base64
t = open('page.html', encoding='utf-8').read()
t = t.replace('@@WASM@@', base64.b64encode(open('build/motor.wasm', 'rb').read()).decode())
open('build/index.html', 'w', encoding='utf-8').write(t)
