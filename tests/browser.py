from pathlib import Path
from playwright.sync_api import sync_playwright
import os,sys

site=Path('build/MBV-1.html').resolve()
with sync_playwright() as p:
    browser=p.chromium.launch(channel=os.getenv('MBV_BROWSER','msedge' if sys.platform=='win32' else '') or None,headless=True)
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
    assert tab.locator('#map').bounding_box()['x']>tab.locator('main').bounding_box()['x']+tab.locator('main').bounding_box()['width']
    assert tab.locator('#encoders .mapped').count()==8 and tab.locator('#controls .mapped').count()==10
    def light(condition):tab.wait_for_function(condition,timeout=4000)
    def lit(*labels):
        light(f"{list(labels)!r}.every(name=>buttons.some(b=>b.title===name && b.matches('.dim,.on')))")
    tab.keyboard.down('a');light("pads[0].classList.contains('on')");tab.keyboard.up('a')
    light("!pads[0].classList.contains('on') && document.querySelector('[title=HOME].on') && document.querySelector('[title=SEQ].dim')")
    lit('LFO','EDIT','GLO','HOME','SAVE','SEQ')
    tab.keyboard.press('6');tab.keyboard.press('=')
    light("document.querySelector('#liveState').textContent==='Solo: lead'")
    lit('OCT-','OCT+','SEL','GLO')
    tab.locator('[title=ALGO]').press('ArrowRight')
    light("document.querySelector('#liveState').textContent==='Solo: chords'")
    tab.keyboard.down('7');light("document.querySelector('#mode').textContent==='Help'")
    light("document.querySelector('[title=K2] .assignment').textContent==='send'")
    assert tab.locator('[title=SELECT] .assignment').text_content()=='tips'
    tab.locator('[title=SELECT]').press('ArrowRight')
    light("document.querySelector('#hint').textContent.includes('2/4 · SOLO')")
    tab.locator('[title=SELECT]').press('ArrowLeft')
    light("document.querySelector('[data-control=SELECT] kbd').textContent==='1/4'")
    tab.screenshot(path=site.parent/'live-labels.png')
    lit('FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC','OCT-','OCT+')
    tab.keyboard.up('7');light("document.querySelector('#mode').textContent==='mixer'")
    assert tab.locator('[data-control=SELECT] kbd').text_content()=='110'
    tab.keyboard.press('=');tab.keyboard.press('-')
    light("document.querySelector('#liveState').textContent==='fill queued'")
    tab.keyboard.press('-');tab.locator('[title=ALGO]').press('ArrowLeft')
    light("!document.querySelector('#liveState').textContent")
    tab.keyboard.press('7');light("document.querySelector('#mode').textContent==='band'")
    tab.keyboard.press('1')
    tab.wait_for_function("document.querySelector('#mode').textContent==='rack'")
    light("document.querySelector('[title=SELECT] .assignment').textContent==='slot'")
    tab.locator('#overlay').click()
    assert not tab.locator('[title=SELECT] .assignment').is_visible()
    tab.locator('#overlay').click()
    assert tab.locator('[title=SELECT] .assignment').is_visible()
    lit('FX','SEL','GLO','OCT-','OCT+')
    def legend_positions():
        return tab.evaluate('''() => Array.from(document.querySelectorAll('.mapped'), row => {
          const label=row.querySelector('strong'), job=row.querySelector('span');
          return [label.offsetTop, job.offsetTop,job.offsetHeight];
        })''')
    before=legend_positions()
    tab.locator('[title=PRESET]').press('ArrowRight')
    tab.wait_for_function("document.querySelector('[data-control=PRESET] kbd').textContent==='Fuzz'")
    tab.locator('[title=ALGO]').press('ArrowRight')
    tab.wait_for_function("document.querySelector('[data-control=SEL] span').textContent==='copy right'")
    assert legend_positions()==before
    for _ in range(3):tab.locator('[title=ALGO]').press('ArrowRight')
    light("document.querySelector('[data-control=SEL] span').textContent==='lead only'")
    tab.keyboard.press('2');tab.keyboard.press('6')
    tab.locator('[title=ALGO]').press('ArrowRight')
    light("document.querySelector('[data-control=K2] kbd').textContent==='0'")
    tab.locator('[title=ALGO]').press('ArrowLeft');tab.keyboard.press('1')
    for _ in range(4):tab.locator('[title=ALGO]').press('ArrowRight')
    light("document.querySelector('[data-control=SEL] span').textContent==='restore sends'")
    assert legend_positions()==before
    tab.keyboard.press('2')
    tab.locator('[title=PRESET]').press('ArrowLeft')
    tab.locator('[title=SEQ]').click()
    tab.wait_for_function("document.querySelector('[data-control=SELECT] span').textContent==='Step'")
    lit('SEL','SEQ','REC','OCT-','OCT+')
    # Factory A lead starts on steps 4 and 12. Held black keys overlay the
    # read-only lights; a moving playhead must not move the edit cursor.
    light("pads[0].classList.contains('on') && pads[6].classList.contains('dim') && pads[19].classList.contains('dim')")
    tab.keyboard.down('w');light("pads[1].classList.contains('on')");tab.keyboard.up('w')
    tab.locator('[title=SELECT]').press('ArrowRight')
    light("pads[2].classList.contains('on') && !pads[0].classList.contains('on')")
    tab.keyboard.press('Space')
    light("pads[6].classList.contains('on') && document.querySelector('[title=PLAY].on')")
    assert tab.locator('[data-control=SELECT] kbd').text_content()=='2'
    tab.keyboard.press('=')
    light("document.querySelector('[title=\"OCT-\"].on') && !pads.some(p=>p.classList.contains('on'))")
    tab.keyboard.press('Space');tab.keyboard.press('-')
    light("pads[2].classList.contains('on') && !document.querySelector('[title=PLAY].on')")
    tab.locator('[title=HOME]').click()
    tab.keyboard.press('Space')
    tab.wait_for_function("document.querySelector('[title=PLAY]').classList.contains('on')",timeout=5000)
    tab.wait_for_timeout(340)
    assert tab.evaluate('Array.from(ctx.getImageData(0,0,1,1).data).join()')=='16,4,24,255'
    tab.keyboard.press('Space')
    tab.locator('[title=LFO]').click()
    tab.wait_for_function("document.querySelector('[data-control=K4] span').textContent==='reverb'")
    lit('SEL','ENV','LFO','SEQ')
    tab.locator('[title=K4]').press('ArrowRight')
    tab.wait_for_function("document.querySelector('[data-control=K4] kbd').textContent==='46'")
    tab.keyboard.press('r')
    tab.wait_for_function("document.querySelector('[title=REC]').classList.contains('on') && document.querySelector('[title=PLAY]').classList.contains('on')")
    assert tab.locator('[title=PLAY].recording').count()==1 and tab.locator('[title=SEL].dim').count()==1
    tab.locator('[title=SEL]').click()
    tab.wait_for_function("!document.querySelector('[title=REC]').classList.contains('on') && !document.querySelector('[title=PLAY]').classList.contains('on')")
    tab.locator('[title=HOME]').click()
    tab.locator('[title=SAVE]').click()
    light("document.querySelector('[title=SEL].dim') && document.querySelector('[title=SAVE].on')")
    lit('SEL','HOME','SAVE')
    tab.locator('[title=SEL]').click()
    light("document.querySelector('[title=SEL].on')")
    tab.locator('[title=SEL]').click()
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
    assert tab.locator('#map').bounding_box()['y']>tab.locator('main').bounding_box()['y']
    assert tab.evaluate('document.documentElement.scrollWidth<=innerWidth')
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
    tab.keyboard.press('4')
    tab.wait_for_function("document.querySelector('[data-control=K4] kbd').textContent==='46'")
    tab.keyboard.press('3')
    tab.wait_for_function("document.querySelector('[data-control=K1] kbd').textContent==='kick'")
    tab.locator('[title=K1]').press('ArrowRight')
    tab.wait_for_function("document.querySelector('[data-control=K1] kbd').textContent==='snare'")
    tab.keyboard.press('a')
    tab.keyboard.press('0')
    tab.wait_for_function("document.querySelector('[data-control=PRESET] kbd').textContent==='snare'")
    light("pads[7].classList.contains('dim') && pads[21].classList.contains('dim')")
    tab.locator('[title=PRESET]').press('ArrowLeft')
    light("pads[14].classList.contains('dim') && !pads[7].classList.contains('dim')")
    tab.set_viewport_size({'width':1080,'height':865})
    tab.evaluate('document.activeElement.blur();window.scrollTo(0,0)')
    tab.wait_for_timeout(260)
    tab.screenshot(path=site.parent/'sequence-lights.png')
    tab.keyboard.press('9');tab.keyboard.down('a');tab.keyboard.down('g')
    light("pads[0].classList.contains('dim') && pads[7].classList.contains('on')")
    light("pads[7].classList.contains('dim') && pads[0].classList.contains('on')")
    tab.keyboard.up('g');tab.keyboard.up('a');tab.keyboard.press('9')

    # Recreate previous on-disk layouts from slot C, side 0. The v5
    # padding byte now used for the room must be ignored, even when nonzero.
    for version,size in [(4,11404),(5,11456),(6,11456),(7,11460)]:
        legacy=first.copy()
        body=bytearray(sum(first[16:19],[]))[:size]
        assert len(body)==size and body[0]==8
        body[0]=version
        if version>=5:body[11449]=12  # shared slot 1: Soft Focus
        stamp=0
        for value in body:stamp=(33*stamp+value)&0xffffffff
        legacy[2]=[version,*first[2][1:8],*stamp.to_bytes(4,'little'),*first[2][12:]]
        legacy[16:19]=[list(body[i:i+3840]) for i in range(0,size,3840)]
        tab.evaluate("data=>localStorage.setItem('mbv1-tapes', JSON.stringify(data))",legacy)
        tab.reload();tab.locator('#start').click()
        tab.wait_for_function("document.querySelector('#status').textContent==='running'")
        tab.keyboard.press('4')
        tab.wait_for_function("document.querySelector('#mode').textContent==='drums'")
        mix='46' if version>=6 else '0'
        assert tab.locator('[data-control=K4] kbd').text_content()==mix
        for _ in range(4):tab.keyboard.press('3')
        expected='Hall' if version==7 else 'Plate'
        light(f"document.querySelector('[data-control=K1] kbd').textContent==='{expected}'")
        assert [tab.locator(f'[data-control=K{i}] kbd').text_content() for i in [2,3,4]]==(['53','52',mix] if version==7 else ['64','57',mix])
        if version<7:
            tab.locator('[title=K1]').press('ArrowRight')
            light("document.querySelector('[data-control=K1] kbd').textContent==='Hall'")
        tab.keyboard.press('6');light("document.querySelector('#mode').textContent==='mixer'")
        for _ in range(2):tab.locator('[title=ALGO]').press('ArrowLeft')
        light("document.querySelector('[data-control=K2] kbd').textContent==='12'")
        tab.keyboard.press('1')
        tab.wait_for_function("document.querySelector('#mode').textContent==='rack'")
        effect=tab.locator('[data-control=PRESET] kbd').text_content()
        assert effect==('Reverse' if version==4 else 'Soft Focus'),(version,effect)
        assert tab.evaluate("JSON.parse(localStorage.getItem('mbv1-tapes'))")==legacy
        print(f'v{version} migration: reverb mix {mix}, pedal assignment correct, original save intact')
    assert not errors,errors
    browser.close()
