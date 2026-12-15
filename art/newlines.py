"""Writes lines_new.h: what Brandon, Gabrielle, Cici, Elia and No Name say, plus the 9x9 reaction tables and
their conversations. Included at the end of lines.h."""
H = '♥'
L = {
 'BR': dict(
  IDLE=['...hey.', 'i need a white monster', 'tired.', 'hm.', "don't look at me like that", 'is it break time yet', 'coffee...',
        "i have a shift later", '...yottsu?', 'nice screen i guess', "i'm fine.", 'sleepy', 'my hair is in my eyes again'],
  CLICK=['...what.', 'hey.', 'stop.', 'ow.', "i'm awake, i'm awake", 'yeah?'],
  DRAG=['put me down.', 'whoa-', '...seriously?', "i'm gonna be sick"],
  THROWN=['AAA-', 'why', 'not cool!!', 'ugh-'],
  LAND=['ow.', 'my back...', 'ugh.', '...cool.'],
  GETUP=["i'm fine.", 'ugh.', '...whatever.', 'that hurt.'],
  WAKE=['huh... i was asleep', 'five more minutes', '...what time is it'],
  PET=['...thanks.', 'oh.', H, "that's... nice"],
  WAVE=['hey.', '...hi.'], HI=['...hey.'], BYE=['see ya.', 'bye.'], ZZZ=['zzz...', '...'],
  WINDOW=['high up here.', "don't drop me."], RIDE=['whoa whoa', 'slow down...'],
  STARE=['...what?', "you're staring."], HOP=['hup.', '...okay.'],
  MORNING=['too early.', 'morning... coffee first'], NIGHT=['should be asleep.', 'night shift vibes'],
  COMFORT=['you okay?', 'hey... you alright?'], TAG=['...fine. tag.', "you're it."], CATCH=['got you.', 'tag.'],
  TAGEND=["i'm out of breath.", 'okay i give up'], KNOCK=['ow!!', 'hey!'], HUG=['...c\'mere.', 'hug?'], HUGBACK=['...' + H, 'oh. okay.'],
  SHOT=['ow!!', 'what the-', 'that HURT', 'why...'], SCARED=['is that a gun??', 'nope.', 'put it down...', 'i just wanna go home'],
  MOURN=['...no.', 'hey. get up.', 'come on...'], REVIVE=['...what happened', "i'm... okay?", 'ow.'], PATCH=['thanks.', 'better.']),
 'GA': dict(
  IDLE=['hmph.', 'what are you looking at?', "don't touch my ears.", 'ugh, boring.', 'i want snacks.', 'my hair is perfect today.',
        'fine.', '...whatever.', 'is anyone even here?', 'this screen is okay i guess', 'hmm.'],
  CLICK=['hey!', "don't poke me.", 'rude!', 'what?', 'hmph!'],
  DRAG=['put me DOWN.', 'my ears!!', 'excuse me?!', 'ugh!!'],
  THROWN=['HEY!!', 'how DARE you', 'AAAA', 'my hair!!'],
  LAND=['ow!', 'ugh.', 'my skirt...', 'rude.'],
  GETUP=['hmph.', "i'm fine. obviously.", 'never again.', '...ow.'],
  WAKE=['wha- i was napping!', 'hmph. awake.', 'five more minutes...'],
  PET=['...okay, maybe that\'s nice.', H, 'hmph... fine.', "don't stop."],
  WAVE=['hi.', 'hey.'], HI=['hmph. hi.'], BYE=['bye.', 'later.'], ZZZ=['zzz', '...mm'],
  WINDOW=['nice view.', 'i like it up here.'], RIDE=['whoa!', 'careful!!'],
  STARE=['...what?', 'stop staring.'], HOP=['hop!', 'boing.'],
  MORNING=['morning. ugh.', 'too early...'], NIGHT=['sleepy...', "it's late."],
  COMFORT=['are you okay?', 'hey... you hurt?'], TAG=['tag! you\'re it!', 'catch me if you can.'], CATCH=['got you!', 'tag!'],
  TAGEND=['i win. obviously.', 'okay okay i\'m tired'], KNOCK=['HEY!', 'watch it!'], HUG=['...fine. hug.', 'c\'mere.'], HUGBACK=['...' + H, 'hmph. okay.'],
  SHOT=['OW!!', 'are you serious?!', 'that hurt!!', 'my dress!!'], SCARED=['is that a GUN?!', 'no no no', 'put that away!!', 'eek!'],
  MOURN=['no...', 'get up!!', 'this isn\'t funny!'], REVIVE=['...what happened?', 'ugh, my head', 'hmph. i\'m fine.'], PATCH=['thanks.', 'better. i guess.']),
 'CI': dict(
  IDLE=[':3', 'hiii :3', 'hehe', 'box head gang', "i'm a fox in a box!", 'yay!!', 'boop', 'what are we doing? :3', 'i love it here!!',
        'snack time?', ':D', 'wiggle wiggle', 'everyone say hi!!'],
  CLICK=['boop! :3', 'hehe hi!', 'eep!', 'hey!! :3', 'what what?'],
  DRAG=['wheee!!', 'up up up!', 'my tail!!', 'flying fox!'],
  THROWN=['WHEEEE', 'aaaa :3', 'flying!!', 'yippee!!'],
  LAND=['oof!', 'hehe ow', 'i\'m okay!!', 'boing!'],
  GETUP=['again!! :3', "i'm okay!", 'hehe', 'that was fun!'],
  WAKE=['huh? :3', 'i\'m up i\'m up!', 'mmm... hi'],
  PET=[H, 'hehe :3', 'more pls!!', H + H, 'purr... wait'],
  WAVE=['hiii!!', 'hello hello!'], HI=['hiii :3'], BYE=['byeee ' + H, 'see you!!'], ZZZ=['zzz :3', 'mmm...'],
  WINDOW=['so high!!', 'look at me!!'], RIDE=['wheee!', 'faster!!'],
  STARE=['hi? :3', 'hehe you\'re looking at me'], HOP=['boing!', 'hop hop :3'],
  MORNING=['good morning!! :3', 'morning!!'], NIGHT=['sleepy fox...', 'night night :3'],
  COMFORT=['are you okay?? ;-;', 'aww come here'], TAG=['tag!! you\'re it :3', 'can\'t catch me!'], CATCH=['gotcha!!', 'tag! :3'],
  TAGEND=['hehe that was fun!', 'okay i\'m tired :3'], KNOCK=['eep!!', 'bonk!'], HUG=['hug!!', 'huggies :3'], HUGBACK=[H, 'hehe ' + H],
  SHOT=['OW!! ;-;', 'eep!!', 'why?? ;-;', 'that hurts!!'], SCARED=['eep!!', 'scary!!', 'hide!!', 'no shooting!! ;-;'],
  MOURN=['no no no ;-;', 'wake up!!', '...?'], REVIVE=['i\'m back!! :3', 'huh? hi!!', 'what happened? :3'], PATCH=['thank you!! :3', 'all better!']),
 'EL': dict(
  IDLE=['hehe...', "i'm watching~", "don't mind me~", 'such a lovely screen~', 'tea time? ' + H, 'how quiet~', 'hm hm hm~',
        'so many little windows~', 'what a nice day for it~', 'smile~'],
  CLICK=['ara~?', 'careful~', 'hehe, yes?', 'do you need something~?'],
  DRAG=['oh my~', 'how bold~', 'put me down, darling~'],
  THROWN=['how rude~!', 'hehe~!', 'oh dear~'],
  LAND=['my dress~', 'ow~', 'clumsy~'],
  GETUP=['how embarrassing~', 'hehe~', 'i\'m fine, darling~'],
  WAKE=['mm~? awake now~', 'you woke me~'],
  PET=['hehe~', H, 'how sweet~'],
  WAVE=['hello~', 'hi hi~'], HI=['hello, darling~'], BYE=['bye bye~', 'see you soon~'], ZZZ=['zzz~', '...'],
  WINDOW=['a lovely view~', 'up here~'], RIDE=['wheee~', 'oh my~'],
  STARE=['see something you like~?', 'hehe~?'], HOP=['hop~', 'hehe~'],
  MORNING=['good morning~', 'early bird~'], NIGHT=['the best hours~', 'such a lovely night~'],
  COMFORT=['are you hurt~?', 'poor thing~'], TAG=['catch me~', "you're it~"], CATCH=['caught you~', 'tag~'],
  TAGEND=['how fun~', 'enough for now~'], KNOCK=['oof~!', 'how rude~'], HUG=['come here~', 'a hug~?'], HUGBACK=[H, 'hehe~'],
  SHOT=['ow~!', 'how rude~', 'that stings~', 'my dress~!'], SCARED=['oh my~', 'how violent~', 'put that away, darling~'],
  MOURN=['...oh.', 'not like this~', 'get up, sweetie~'], REVIVE=['hehe~ i\'m back~', 'what happened~?'], PATCH=['thank you~', 'how kind~']),
 'NN': dict(
  IDLE=['huh?', 'where am i', 'the floor is so nice', 'what\'s going on', 'i forgot', 'hehe... dirt', 'hm?', 'clockwise...',
        'is it tuesday', 'pretty lights', 'i like this rock', '...wait what'],
  CLICK=['huh?', 'wh-what?', 'hi?', 'oh. hello', '?'],
  DRAG=['wheee', 'where are we going', 'oh i\'m floating', 'huh'],
  THROWN=['wooo', 'huh-', 'oh no', 'flying'],
  LAND=['ow', 'oh. floor', 'hehe', 'the ground!'],
  GETUP=['where was i', 'huh', 'hehe', 'i\'m okay'],
  WAKE=['huh? who', 'was i asleep', 'oh. hi'],
  PET=['oh...', H, 'hehe', 'nice'],
  WAVE=['hi', 'hello?'], HI=['huh? hi'], BYE=['bye...?', 'see you'], ZZZ=['zzz', '...'],
  WINDOW=['so high', 'i can see everything'], RIDE=['wheee', 'we\'re moving'],
  STARE=['...hi?', 'huh?'], HOP=['boing', 'hehe'],
  MORNING=['is it morning', 'sun!'], NIGHT=['is it night', 'stars...'],
  COMFORT=['are you okay?', 'huh? you fell'], TAG=['tag?', 'you\'re it?'], CATCH=['got you?', 'tag!'],
  TAGEND=['wait what were we doing', 'i forgot the rules'], KNOCK=['oof', 'huh?!'], HUG=['hug?', 'oh. hug'], HUGBACK=['...' + H, 'hehe'],
  SHOT=['ow?', 'huh-', 'that hurt', 'what was that'], SCARED=['loud!!', 'huh?!', 'what\'s that'],
  MOURN=['huh? wake up', '...?', 'are you sleeping?'], REVIVE=['huh? where am i', 'hi again'], PATCH=['oh. thanks', 'nice']),
}

def cstr(t):
    out, prev_hex = [], False
    for ch in t:
        o = ord(ch)
        if o > 126:
            out.append('\\x%04x' % o); prev_hex = True
        else:
            if prev_hex and ch in '0123456789abcdefABCDEF': out.append('" L"')
            if ch == '"': out.append('\\"')
            elif ch == '\\': out.append('\\\\')
            else: out.append(ch)
            prev_hex = False
    return 'L"' + ''.join(out) + '"'

POOLS = ['IDLE', 'CLICK', 'DRAG', 'THROWN', 'LAND', 'GETUP', 'WAKE', 'PET', 'WAVE', 'HI', 'BYE', 'ZZZ', 'WINDOW', 'RIDE', 'STARE', 'HOP',
         'MORNING', 'NIGHT', 'COMFORT', 'TAG', 'CATCH', 'TAGEND', 'KNOCK', 'HUG', 'HUGBACK', 'SHOT', 'SCARED', 'MOURN', 'REVIVE', 'PATCH']
NAMES = ['Clockwise', 'Counterclockwise', 'Mina', 'Yottsu', 'Brandon', 'Gabrielle', 'Cici', 'Elia', 'No Name']
WHO = ['CLOCKWISE', 'CCW', 'MINA', 'YOTTSU', 'BRANDON', 'GABRIELLE', 'CICI', 'ELIA', 'NONAME']

# who shouts what when someone is thrown (watcher x thrown)
REACT = {
 'CLOCKWISE': ['', 'HAHA', 'p,ut h,er d,own!!', 'th,at\'s m,y s,on!!', 'h,ey!!', 'w,hoa', '¡c,uidado!', 'h,uh', "w,here's h,e g,oing"],
 'CCW':       ['BROTHER lol', '', 'mina!!', 'kiddo!!', 'brandon!! lol', 'gabby!!', 'fly cici fly!!', 'lmao elia', 'no name?? lol'],
 'MINA':      ['...he\'ll be fine.', 'mia...', '', 'be careful with him!', 'oh dear.', 'gently, please.', 'careful!', 'hm.', '...oh.'],
 'YOTTSU':    ['DAD!!', 'aunt mia\'s flying!!', 'MOM!!', '', 'BRANDON!!', 'WOW!!', 'cici!!', 'whoa!!', 'he\'s flying!!'],
 'BRANDON':   ['...dude.', 'whoa.', 'hey, careful.', 'YOTTSU-', '', 'gabrielle!', 'yikes.', '...huh.', 'uh.'],
 'GABRIELLE': ['hmph. deserved.', 'whoa!', 'hey!!', 'careful!!', 'HA.', '', 'cici!!', 'serves her right.', '...what.'],
 'CICI':      ['wheee!! :3', 'mia flying!!', 'mina!!', 'yottsu!!', 'brandon!!', 'gabby!!', '', 'elia!!', 'no name!! :3'],
 'ELIA':      ['hehe~', 'oh my~', 'how rough~', 'little one~!', 'hehe~', 'oh dear~', 'cute~', '', 'hehe~ he didn\'t notice~'],
 'NONAME':    ['clockwise!!', 'huh?', 'oh?', 'wheee?', 'huh', 'whoa', 'fox!!', 'huh?', ''],
}
DOWN = {
 'CLOCKWISE': ['', 'h,ermana!!', 'MINA!!', 'YOTTSU!! n,o n,o n,o', 'h,ey, k,id!!', 'n,o n,o', '¿c,ici?!', '...e,lia?', 'h,ey,, w,ake up,,'],
 'CCW':       ['BROTHER!!', '', 'MINA!!', 'KIDDO!!', 'brandon!!', 'GABBY!!', 'CICI!!', 'elia!!', 'no name!!'],
 'MINA':      ['...no. no no no.', 'mia!', '', 'YOTTSU!', 'brandon!', 'gabrielle!', 'cici!', 'elia...', '...!'],
 'YOTTSU':    ['DAD!! ;-;', 'AUNT MIA!!', 'MOM!! ;-;', '', 'BRANDON!! ;-;', 'GABRIELLE!!', 'CICI!!', 'elia??', 'no name!!'],
 'BRANDON':   ['...hey!', 'mia!!', 'mina!', 'YOTTSU!!', '', 'GABRIELLE!!', 'cici!', '...elia?', 'hey...'],
 'GABRIELLE': ['clockwise!', 'mia!!', 'mina!!', 'yottsu!!', '...brandon?!', '', 'CICI!!', 'elia?!', 'no name!'],
 'CICI':      ['CLOCKWISE!! ;-;', 'MIA!!', 'MINA!!', 'YOTTSU!!', 'BRANDON!!', 'GABBY!!', '', 'ELIA!!', 'NO NAME!! ;-;'],
 'ELIA':      ['...oh~', 'oh my...', 'mina...', 'little one...', '...oh.', 'oh dear...', 'cici...', '', '...hm.'],
 'NONAME':    ['CLOCKWISE?!', 'huh?', 'oh no', 'wake up?', 'huh', 'oh', 'fox?', 'huh?', ''],
}
CONVOS = [
 ('YOTTSU', 'BRANDON', 'abab', ['brandon!! hi!!', '...hey, yottsu.', 'wanna play??', '...maybe after coffee.']),
 ('BRANDON', 'GABRIELLE', 'aba', ['...hey.', 'hmph.', '...okay then.']),
 ('GABRIELLE', 'BRANDON', 'abab', ['you again.', '...me again.', 'hmph.', '...cool.']),
 ('CICI', 'CLOCKWISE', 'abab', ['hiii clockwise!! :3', 'h,i c,ici', 'you\'re my favorite!!', '...th,anks ' + H]),
 ('CICI', 'YOTTSU', 'abab', ['yottsu!! :3', 'CICI!!', 'tag??', 'TAG!!']),
 ('CICI', 'MINA', 'aba', ['hi mina!! :3', 'hello, cici.', 'hehe ' + H]),
 ('NONAME', 'CLOCKWISE', 'abab', ['clockwise...', '...h,i n,o n,ame', 'hehe', 'w,hy are y,ou st,aring']),
 ('NONAME', 'CCW', 'aba', ['huh? clock?', 'wrong clock lol', 'oh']),
 ('ELIA', 'CLOCKWISE', 'abab', ['hello, darling~', '...h,i e,lia', 'you look tired~', 'i,\'m al,ways t,ired']),
 ('ELIA', 'GABRIELLE', 'aba', ['what cute ears~', "don't touch them.", 'hehe~']),
 ('CCW', 'CICI', 'abab', ['cici!! yams??', 'yams!! :3', 'YAMS', 'YAAAMS']),
 ('MINA', 'NONAME', 'aba', ['are you lost?', 'huh? maybe', '...i\'ll walk with you.']),
 ('BRANDON', 'CICI', 'abab', ['...hey, cici.', 'hiii brandon!! :3', 'you\'re loud.', 'hehe ' + H]),
 ('ELIA', 'NONAME', 'aba', ['hello there~', 'huh? hi', 'hehe~ how cute~']),
 ('GABRIELLE', 'YOTTSU', 'aba', ['hey yottsu.', 'gabrielle!! hi hi!!', '...cute.']),
]

out = ['/* generated by art/newlines.py: Brandon, Gabrielle, Cici, Elia, No Name */']
for p, d in L.items():
    for pool in POOLS:
        out.append('static const wchar_t *%s_%s[] = { %s };' % (p, pool, ', '.join(cstr(t) for t in d[pool])))
open('lines_new.h', 'w').write('\n'.join(out) + '\n')

def table(name, T):
    rows = []
    for w in WHO:
        rows.append('    /* %-10s */ { %s },' % (w.lower(), ', '.join(cstr(t) for t in T[w])))
    return 'static const wchar_t *%s[WHO_COUNT][WHO_COUNT] = {\n%s\n};\n' % (name, '\n'.join(rows))
open('lines_tables.h', 'w').write(table('REACT', REACT) + table('DOWN', DOWN))
conv = []
for a, b, who, ls in CONVOS:
    conv.append('    { WHO_%s, WHO_%s, "%s", { %s } },' % (a, b, who, ', '.join(cstr(t) for t in ls)))
open('lines_convos.inc', 'w').write('\n'.join(conv) + '\n')
print('ok', sum(len(v) for d in L.values() for v in d.values()), 'lines')
