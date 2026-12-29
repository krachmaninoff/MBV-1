from pathlib import Path
from playwright.sync_api import sync_playwright
import sys

site=Path('build/MBV-1.html').resolve()
with sync_playwright() as p:
    browser=p.chromium.launch(channel='msedge' if sys.platform=='win32' else 'chromium',headless=True)
    tab=browser.new_page(viewport={'width':1080,'height':865})
    errors=[]
    tab.on('pageerror',lambda e: errors.append(str(e)))
    tab.on('console',lambda m: print(m.text) if m.type=='error' else None)
    tab.goto(site.as_uri())
    tab.locator('#start').click()
    tab.wait_for_timeout(3600)
    print(tab.locator('#status').inner_text(),errors)
    tab.screenshot(path=site.parent/'player.png')
    assert tab.locator('#status').inner_text()=='running'
    tab.keyboard.press('Space')
    tab.wait_for_function("document.querySelector('[title=PLAY]').classList.contains('on')",timeout=5000)
    tab.wait_for_timeout(340)
    assert tab.evaluate('Array.from(ctx.getImageData(0,0,1,1).data).join()')=='16,4,24,255'
    tab.keyboard.press('Space')
    tab.locator('[title=LFO]').click()
    tab.locator('[title=REC]').click()
    tab.wait_for_function("document.querySelector('[title=REC]').classList.contains('on') && document.querySelector('[title=PLAY]').classList.contains('on')")
    tab.locator('[title=SEL]').click()
    tab.wait_for_function("!document.querySelector('[title=REC]').classList.contains('on') && !document.querySelector('[title=PLAY]').classList.contains('on')")
    tab.locator('[title=HOME]').click()
    for label in ['SAVE','SEL','SEL']:
        tab.locator(f'[title={label}]').click()
    tab.wait_for_function("localStorage.getItem('mbv1-tapes')?.length>10000",timeout=5000)
    saved=tab.evaluate("localStorage.getItem('mbv1-tapes')")
    assert tab.locator('#item option').count()==32
    tab.locator('#listen').click()
    tab.wait_for_function("document.querySelector('#now').textContent.includes('Sky Ferry')")
    tab.locator('#next').click()
    tab.wait_for_function("document.querySelector('#now').textContent.includes('Still Tides')")
    tab.wait_for_timeout(1250)
    tab.screenshot(path=site.parent/'listening.png')
    tab.locator('#kind').select_option(index=1)
    assert tab.locator('#item option').count()==256
    tab.locator('#item').select_option('255')
    tab.locator('#all').click()
    tab.wait_for_function("document.querySelector('#now').textContent.includes('lace & air')",timeout=13500)
    tab.locator('#kind').select_option(index=2)
    assert tab.locator('#item option').count()==36
    tab.locator('#item').select_option('35')
    tab.wait_for_function("document.querySelector('#now').textContent.includes('Razor tape')")
    tab.locator('#listen').click()
    tab.wait_for_function("document.querySelector('#listen').textContent==='Listen'")
    assert tab.evaluate("localStorage.getItem('mbv1-tapes')")==saved
    tab.wait_for_function("!document.querySelector('[title=PLAY]').classList.contains('on')")
    tab.set_viewport_size({'width':390,'height':810})
    tab.wait_for_timeout(300)
    assert tab.locator('#start').bounding_box()['y']==tab.locator('#zoom').bounding_box()['y']
    tab.screenshot(path=site.parent/'phone.png')
    # Save to C, reload the page, then save at the default destination.
    # C's manifest must change sides while A's remains untouched.
    tab.locator('[title=SAVE]').click()
    tab.locator('[title=K2]').press('ArrowRight')
    tab.locator('[title=K2]').press('ArrowRight')
    for _ in range(2):tab.locator('[title=SEL]').click()
    tab.wait_for_function("JSON.parse(localStorage.getItem('mbv1-tapes'))[29]?.[0]===2",timeout=5000)
    first=tab.evaluate("JSON.parse(localStorage.getItem('mbv1-tapes'))")
    assert first[2] and first[28] is None
    tab.reload();tab.locator('#start').click()
    tab.wait_for_function("document.querySelector('#status').textContent==='running'")
    for label in ['SAVE','SEL','SEL']:tab.locator(f'[title={label}]').click()
    tab.wait_for_function("JSON.parse(localStorage.getItem('mbv1-tapes'))[2][4]===1",timeout=5000)
    assert first[0]==tab.evaluate("JSON.parse(localStorage.getItem('mbv1-tapes'))[0]")
    assert not errors,errors
    browser.close()
