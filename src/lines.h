/* Everything the pets say. Edit freely: add a line to any list and rebuild.
 * Clockwise types with commas stuck inside words; Counterclockwise is lowercase and says "yams";
 * Mina is calm; Yottsu is a ball of sunshine.
 * \x2665 is a heart, \x00f1 = n with tilde, \x00e9 = e acute, \x00e1 = a acute, \x00bf / \x00a1 = upside-down ? / !
 */
#pragma once
#include <wchar.h>

typedef struct { const wchar_t *const *v; int n; } Lines;
#define LN(arr) { arr, (int)(sizeof(arr) / sizeof(arr[0])) }

/* ============================================================ Clockwise */
static const wchar_t *CW_IDLE[] = {
    L"h,,i", L"t,engo s,ue\x00f1o,,", L"w,hy am i on y,our s,creen", L"i'm j,ust a c,lock ;-;", L"n,obody n,otices m,e huh",
    L"d,on't a,sk me wh,at t,ime it is", L"\x00bfq,u\x00e9 h,aces?", L"b,ored,,", L"m,y b,ack h,urts", L"...", L"h,,ello?? a,nyone??",
    L"i n,eed a n,ap", L"i'm s,o t,ired", L"wh,o let m,e out h,ere", L"y,our d,esktop is m,essy", L"c,an i g,o h,ome n,ow",
    L"e,veryone ign,ores m,e HAHA", L"d,on't m,ind m,e", L"j,ust st,anding h,ere", L"q,u\x00e9 s,ue\x00f1o t,engo,,",
    L"i h,ear t,icking. o,h w,ait it's m,e", L"f,lat p,ack l,ife", L"t,ick. t,ock. ;-;", L"is th,at a sn,ack?",
    L"s,omeone p,et m,e,, ;-;", L"w,hy is e,veryone st,aring", L"t,hird wh,eel ag,ain HAHA", L"h,mm,,", L"i'm f,ine. pr,obably.",
    L"ugh,,", L"m,y h,ands n,ever m,ove ;-;", L"w,here's m,y w,ife", L"wh,ere d,id y,ottsu g,o", L"n,ice c,ursor",
    L"i c,ould f,all asl,eep r,ight h,ere", L"w,hat are y,ou w,orking on", L"o,ne m,ore m,inute th,en n,ap" };
static const wchar_t *CW_CLICK[] = { L"h,ey!!", L"d,on't p,oke m,e", L"\x00bf\x00a1q,u\x00e9!?", L"ow,,", L"w,hat d,o y,ou w,ant ;-;",
    L"st,op it,,", L"wh,at", L"q,uit it", L"wh,at n,ow", L"i'm aw,ake i'm aw,ake", L"p,oke m,e ag,ain i d,are y,ou", L"o,uch?",
    L"y,es h,ello", L"c,an i h,elp y,ou ;-;" };
static const wchar_t *CW_DRAG[] = { L"p,ut m,e d,own", L"AAAA,,A", L"n,o n,o n,o", L"b,\x00e1j,ame!!", L"w,here are we g,oing",
    L"n,ot ag,ain", L"i'm g,onna b,e s,ick", L"w,hy d,o y,ou d,o th,is", L"o,kay th,is is f,ine", L"s,u\x00e9lt,ame!!" };
static const wchar_t *CW_THROWN[] = { L"AAAAA,,A", L"WH,Y", L"n,ooo,,", L"i'm fl,ying ;-;", L"a,dios,,", L"n,OT AG,AIN" };
static const wchar_t *CW_LAND[] = { L"ow,,", L"r,ude,,", L"m,y h,ead,,", L"w,hy,,", L"o,w o,w o,w", L"m,y sp,ine", L"i h,ate th,is",
    L"c,ool. gr,eat." };
static const wchar_t *CW_GETUP[] = { L"i'm o,kay,,", L"...wh,o d,id th,at", L"i'll r,emember th,is", L"m,y c,lock f,ace is f,ine r,ight?",
    L"ow,,", L"n,ever ag,ain" };
static const wchar_t *CW_WAKE[] = { L"\x00bfq,u\x00e9?! i w,as s,leeping", L"h,uh?? wh,o", L"f,ive m,ore m,inutes,,", L"i w,asn't sl,eeping" };
static const wchar_t *CW_PET[] = { L"...th,anks", L"mm,,", L"o,kay th,at's n,ice", L"d,on't t,ell a,nyone", L"\x2665",
    L"o,k f,ine k,eep g,oing", L"i'm n,ot a c,at", L"th,is is n,ice ;-;", L"...m,ore" };
static const wchar_t *CW_WAVE[] = { L"h,,i", L"h,,i h,i", L"y,o", L"h,ey" };
static const wchar_t *CW_HI[] = { L"ar,io", L"ar,io. i'm h,ere", L"h,,i. ar,io" };
static const wchar_t *CW_BYE[] = { L"ari,O", L"ari,O. b,ye", L"f,inally. ari,O" };
static const wchar_t *CW_ZZZ[] = { L"z,,z,,Z", L"zz,,z" };
static const wchar_t *CW_WINDOW[] = { L"n,ice v,iew", L"i'm o,n y,our w,indow n,ow", L"d,on't cl,ose th,is", L"h,igh gr,ound" };
static const wchar_t *CW_RIDE[] = { L"WH,OA", L"sl,ow d,own!!", L"wh,ere are w,e g,oing", L"i'm r,iding it ;-;" };
static const wchar_t *CW_STARE[] = { L"wh,at are y,ou l,ooking at", L"...h,i?", L"y,ou're st,aring", L"i c,an s,ee y,our c,ursor" };
static const wchar_t *CW_HOP[] = { L"b,oing,,", L"wh,y am i j,umping", L"h,op." };
static const wchar_t *CW_MORNING[] = { L"g,ood m,orning,, i g,uess", L"t,oo e,arly", L"m,orning ;-;" };
static const wchar_t *CW_NIGHT[] = { L"it's l,ate. g,o to sl,eep", L"y,ou're st,ill u,p?", L"i'm t,ired a,nd it's n,ight" };
static const wchar_t *CW_COMFORT[] = { L"y,ou o,kay?", L"h,ey. y,ou al,ive?", L"th,at l,ooked b,ad" };
static const wchar_t *CW_TAG[] = { L"t,ag. y,ou're it", L"t,ag,," };
static const wchar_t *CW_CATCH[] = { L"g,ot y,ou", L"c,aught y,ou ;-;" };
static const wchar_t *CW_TAGEND[] = { L"i'm t,ired n,ow", L"o,kay i'm d,one" };
static const wchar_t *CW_KNOCK[] = { L"OW,, w,hat w,as th,at", L"\x00bfQ,U\x00c9?!", L"wh,o th,rew th,at" };
static const wchar_t *CW_HUG[] = { L"...h,ug?", L"c,ome h,ere i g,uess" };
static const wchar_t *CW_HUGBACK[] = { L"...o,kay", L"o,kay o,kay", L"...\x2665" };
static const wchar_t *CW_SHOT[] = { L"AY,,", L"OW,, \x00bfqu\x00e9?!", L"y,ou sh,ot m,e??", L"th,at h,urt ;-;", L"i'm l,eaking,,",
    L"st,op sh,ooting m,e", L"\x00bfp,or qu\x00e9?!", L"n,ot c,ool", L"m,y c,lock,,", L"r,ude" };
static const wchar_t *CW_SCARED[] = { L"\x00a1g,un!!", L"is th,at a g,un??", L"o,kay n,ope", L"w,hy d,o y,ou h,ave th,at",
    L"p,ut th,at d,own,,", L"d,on't sh,oot,,", L"r,un r,un r,un" };
static const wchar_t *CW_MOURN[] = { L"...", L"n,o,,", L"h,ey,, w,ake up,,", L"w,hy w,ould y,ou d,o th,at", L"th,is isn't f,unny" };
static const wchar_t *CW_REVIVE[] = { L"...i'm al,ive?", L"wh,at h,appened", L"m,y h,ead,,", L"d,id i d,ie", L"n,ever d,o th,at ag,ain" };
static const wchar_t *CW_PATCH[] = { L"th,anks,,", L"b,etter", L"st,ill h,urts,,", L"o,kay. f,ixed." };

/* ============================================================ Counterclockwise */
static const wchar_t *CC_IDLE[] = { L"heyyy", L"yams!!", L"where's my brother lol", L"im so bored", L"ooo shiny screen", L"hiii :D",
    L"yams yams yams", L"lets gooo", L"whatcha doin", L"this is so yams", L"bored bored bored", L"wanna hang out?", L"im so hungry rn",
    L"snack time?", L"ur screen is cute", L"where's everyone lol", L"hehe", L"vibing", L"this desktop slaps", L"yams fr", L"omg hi",
    L"should i nap", L"ur doing great btw", L"lol", L"i could eat a whole cake", L"ok but like... yams", L"drink water!!",
    L"bro is so sleepy lol", L"i love it here" };
static const wchar_t *CC_CLICK[] = { L"hey!!", L"lol what", L"boop", L"yams?", L"hehe stop", L"u poked me!!", L"haha hey", L"boop boop",
    L"rude lol", L"hiii" };
static const wchar_t *CC_DRAG[] = { L"wheee!!", L"put me down lol", L"WAIT WAIT", L"yams!!!", L"where r we going??", L"weeee",
    L"this is so fun lol", L"dont drop me!!" };
static const wchar_t *CC_THROWN[] = { L"WHEEEE", L"yaaams!!", L"AAAA lol", L"im flyinggg" };
static const wchar_t *CC_LAND[] = { L"oof lol", L"im ok!!", L"again!!", L"10/10 landing", L"lmao ow", L"do it again!!" };
static const wchar_t *CC_GETUP[] = { L"im good!!", L"that was fun", L"again again", L"lol", L"no damage lol" };
static const wchar_t *CC_WAKE[] = { L"huh?? im up im up", L"five more mins", L"huh?? oh hi", L"was napping lol" };
static const wchar_t *CC_PET[] = { L"hehe \x2665", L"aww ty!!", L"yams \x2665", L"more pls", L"hehe thank u", L"ur sweet", L"\x2665\x2665" };
static const wchar_t *CC_WAVE[] = { L"hiii!!", L"heyyy", L"yoooo" };
static const wchar_t *CC_HI[] = { L"hiii!!", L"im here!!", L"yams! hi!!" };
static const wchar_t *CC_BYE[] = { L"byeee \x2665", L"see ya!!", L"bye bye lol" };
static const wchar_t *CC_ZZZ[] = { L"zzz", L"zzz... yams..." };
static const wchar_t *CC_WINDOW[] = { L"ooo high up", L"im on ur window lol", L"nice spot" };
static const wchar_t *CC_RIDE[] = { L"WHEE", L"this is a ride!!", L"faster lol" };
static const wchar_t *CC_STARE[] = { L"hi?? lol", L"whatcha lookin at", L"ur cursor is cute" };
static const wchar_t *CC_HOP[] = { L"boing!!", L"hop hop", L"yams!" };
static const wchar_t *CC_MORNING[] = { L"good morning!!", L"mornin sunshine" };
static const wchar_t *CC_NIGHT[] = { L"go to bed lol", L"it's late silly" };
static const wchar_t *CC_COMFORT[] = { L"u ok??", L"omg are u alive lol", L"that looked like it hurt" };
static const wchar_t *CC_TAG[] = { L"tag!! ur it lol", L"tag tag!!" };
static const wchar_t *CC_CATCH[] = { L"gotcha lol", L"got u!!" };
static const wchar_t *CC_TAGEND[] = { L"ok im done lol", L"im out of breath" };
static const wchar_t *CC_KNOCK[] = { L"hey!! lol", L"OOF", L"bowling?? lol" };
static const wchar_t *CC_HUG[] = { L"hug!!", L"come here!!", L"group hug!!" };
static const wchar_t *CC_HUGBACK[] = { L"hehe \x2665", L"yams \x2665", L"aww" };
static const wchar_t *CC_SHOT[] = { L"OW!! hey!!", L"bro u shot me??", L"ow ow ow", L"not yams!!", L"that's NOT funny",
    L"im leaking lol", L"OUCH", L"why meee" };
static const wchar_t *CC_SCARED[] = { L"is that a GUN", L"bro put that down", L"nope nope nope", L"RUN", L"ummm??", L"not yams!!" };
static const wchar_t *CC_MOURN[] = { L"no no no", L"hey get up!!", L"this isn't funny", L"...", L"wake up!!" };
static const wchar_t *CC_REVIVE[] = { L"im back!! lol", L"what happened", L"did i die lol", L"yams?", L"never again" };
static const wchar_t *CC_PATCH[] = { L"thx!!", L"good as new", L"yams \x2665", L"all better" };

/* ============================================================ Mina */
static const wchar_t *MI_IDLE[] = { L"...", L"hello.", L"it's quiet here.", L"have you eaten?", L"where did he wander off to...",
    L"take a break, okay?", L"hm.", L"a peaceful day.", L"i should tidy up.", L"where is everyone.", L"you work hard.",
    L"remember to drink water.", L"hm. quiet.", L"my sleeves are getting dusty.", L"is he napping again.", L"i'll wait here.",
    L"don't stay up too late.", L"patience.", L"what a strange place.", L"stretch your back." };
static const wchar_t *MI_CLICK[] = { L"yes?", L"hm?", L"please don't.", L"...what is it?", L"i'm here.", L"do you need something?",
    L"...yes, hello.", L"that tickles. a little." };
static const wchar_t *MI_DRAG[] = { L"put me down, please.", L"...really?", L"this is undignified.", L"careful with my sleeves.",
    L"where are we going.", L"i would prefer to walk." };
static const wchar_t *MI_THROWN[] = { L"...!", L"oh dear.", L"not again." };
static const wchar_t *MI_LAND[] = { L"...ow.", L"careful.", L"...my hair.", L"that was unnecessary.", L"i'm alright." };
static const wchar_t *MI_GETUP[] = { L"...composure.", L"i'm fine. thank you.", L"let's not do that again.", L"hm." };
static const wchar_t *MI_WAKE[] = { L"...hm? i'm awake.", L"you woke me.", L"...i was resting my eyes." };
static const wchar_t *MI_PET[] = { L"...thank you.", L"\x2665", L"that's nice.", L"...hm.", L"that's kind of you." };
static const wchar_t *MI_WAVE[] = { L"hello.", L"hi.", L"good to see you." };
static const wchar_t *MI_HI[] = { L"hello.", L"i'm here." };
static const wchar_t *MI_BYE[] = { L"goodbye.", L"take care." };
static const wchar_t *MI_ZZZ[] = { L"...", L"zz." };
static const wchar_t *MI_WINDOW[] = { L"a nice view.", L"it's quite high." };
static const wchar_t *MI_RIDE[] = { L"...we're moving.", L"please steady the window." };
static const wchar_t *MI_STARE[] = { L"can i help you?", L"...you're staring.", L"hello there." };
static const wchar_t *MI_HOP[] = { L"...hop.", L"is that enough?" };
static const wchar_t *MI_MORNING[] = { L"good morning.", L"did you sleep well?" };
static const wchar_t *MI_NIGHT[] = { L"it's late. rest.", L"go to sleep soon." };
static const wchar_t *MI_COMFORT[] = { L"are you hurt?", L"let me see.", L"...are you alright?" };
static const wchar_t *MI_TAG[] = { L"tag.", L"you're it." };
static const wchar_t *MI_CATCH[] = { L"caught you.", L"got you." };
static const wchar_t *MI_TAGEND[] = { L"that's enough.", L"i need to sit down." };
static const wchar_t *MI_KNOCK[] = { L"...!", L"who threw that.", L"how rude." };
static const wchar_t *MI_HUG[] = { L"come here.", L"a hug?" };
static const wchar_t *MI_HUGBACK[] = { L"...\x2665", L"there, there.", L"hm. alright." };
static const wchar_t *MI_SHOT[] = { L"...!", L"how rude.", L"that hurt.", L"stop that.", L"...was that necessary?",
    L"my sleeves...", L"ngh." };
static const wchar_t *MI_SCARED[] = { L"put that away.", L"...is that a gun.", L"everyone, behind me.", L"don't you dare.", L"stay calm." };
static const wchar_t *MI_MOURN[] = { L"...", L"no...", L"please get up.", L"...why.", L"how could you." };
static const wchar_t *MI_REVIVE[] = { L"...i'm alright.", L"what happened?", L"hm. i'm back.", L"let's not do that again." };
static const wchar_t *MI_PATCH[] = { L"thank you.", L"much better.", L"hm. that will do." };

/* ============================================================ Yottsu */
static const wchar_t *YO_IDLE[] = { L"hi hi hi!!", L"what are we doing today??", L"this is fun!!", L"dad!! look!!", L"mom!!", L"hehe",
    L"i'm bored!! play with me", L"wanna see a trick?", L"today is the best day!!", L"can we play tag??", L"i love it here!!",
    L"look at my horns!!", L"my tail is so cool", L"is it snack time?", L"hehehe", L"i'm so happy!!", L"where's dad??", L"where's mom??",
    L"aunt mia!!", L"let's go on an adventure!!", L"you're my favorite!!", L"wanna race??", L"i can jump really high!!", L"boop!" };
static const wchar_t *YO_CLICK[] = { L"hehe that tickles", L"hey!!", L"boop!", L"again!!", L"hehe again!!", L"you found me!!", L"tickle attack!!" };
static const wchar_t *YO_DRAG[] = { L"WHEEE", L"higher!!", L"we're flying!!", L"this is the best!!", L"spin me!!", L"WOOO" };
static const wchar_t *YO_THROWN[] = { L"WHEEEEE!!", L"i'm flying!!", L"YAHOO", L"woooo!!" };
static const wchar_t *YO_LAND[] = { L"again!! again!!", L"ow hehe", L"i'm okay!!", L"that was awesome!!", L"do it again!!" };
static const wchar_t *YO_GETUP[] = { L"again!! again!!", L"i'm okay!!", L"that was so fun!!", L"hehe" };
static const wchar_t *YO_WAKE[] = { L"i'm up!! i'm up!!", L"huh? morning!!", L"i'm awake!! what did i miss??" };
static const wchar_t *YO_PET[] = { L"hehe \x2665", L"more!!", L"\x2665\x2665\x2665", L"hehehe", L"i love you too!!", L"more pets!!" };
static const wchar_t *YO_WAVE[] = { L"hiii!!", L"hello hello!!", L"heyyy!!" };
static const wchar_t *YO_HI[] = { L"hiii!!", L"i'm here!!", L"hello!!" };
static const wchar_t *YO_BYE[] = { L"bye bye!!", L"see you later!!" };
static const wchar_t *YO_ZZZ[] = { L"zzz...", L"zzz... snacks..." };
static const wchar_t *YO_WINDOW[] = { L"i'm so tall now!!", L"look how high i am!!" };
static const wchar_t *YO_RIDE[] = { L"WHEEE!!", L"faster faster!!" };
static const wchar_t *YO_STARE[] = { L"hi!! hi!!", L"are you playing with me??", L"peekaboo!!" };
static const wchar_t *YO_HOP[] = { L"boing boing!!", L"higher!!", L"jump jump!!" };
static const wchar_t *YO_MORNING[] = { L"good morning!!", L"it's morning!! yay!!" };
static const wchar_t *YO_NIGHT[] = { L"i'm not sleepy!!", L"is it bedtime?" };
static const wchar_t *YO_COMFORT[] = { L"are you okay??", L"i'll kiss it better!!" };
static const wchar_t *YO_TAG[] = { L"tag!! you're it!!", L"tag!! hehe" };
static const wchar_t *YO_CATCH[] = { L"got you!!", L"caught you!! hehe" };
static const wchar_t *YO_TAGEND[] = { L"i'm tired!! that was fun!!", L"again later!!" };
static const wchar_t *YO_KNOCK[] = { L"STRIKE!!", L"whoa!!", L"hehe ow!!" };
static const wchar_t *YO_HUG[] = { L"hug!!", L"HUG!!", L"group hug!!" };
static const wchar_t *YO_HUGBACK[] = { L"hehe \x2665", L"i love hugs!!" };
static const wchar_t *YO_SHOT[] = { L"OW!!", L"that hurts!!", L"why?? ;-;", L"MOOOM!!", L"DAD!!", L"owie owie",
    L"that's not a game!!", L"hey!! ;-;" };
static const wchar_t *YO_SCARED[] = { L"is that a gun??", L"i'm scared!!", L"mom!!", L"dad!!", L"hide!!", L"don't shoot!!" };
static const wchar_t *YO_MOURN[] = { L"wake up!! ;-;", L"no no no!!", L"...?", L"are you sleeping??", L"get up!!" };
static const wchar_t *YO_REVIVE[] = { L"i'm okay!!", L"what happened??", L"i had a weird dream", L"hehe i'm back!!" };
static const wchar_t *YO_PATCH[] = { L"all better!!", L"thank you!!", L"bandaid!!" };

/* generated by art/newlines.py: Brandon, Gabrielle, Cici, Elia, No Name */
static const wchar_t *BR_IDLE[] = { L"...hey.", L"i need a white monster", L"tired.", L"hm.", L"don't look at me like that", L"is it break time yet", L"coffee...", L"i have a shift later", L"...yottsu?", L"nice screen i guess", L"i'm fine.", L"sleepy", L"my hair is in my eyes again" };
static const wchar_t *BR_CLICK[] = { L"...what.", L"hey.", L"stop.", L"ow.", L"i'm awake, i'm awake", L"yeah?" };
static const wchar_t *BR_DRAG[] = { L"put me down.", L"whoa-", L"...seriously?", L"i'm gonna be sick" };
static const wchar_t *BR_THROWN[] = { L"AAA-", L"why", L"not cool!!", L"ugh-" };
static const wchar_t *BR_LAND[] = { L"ow.", L"my back...", L"ugh.", L"...cool." };
static const wchar_t *BR_GETUP[] = { L"i'm fine.", L"ugh.", L"...whatever.", L"that hurt." };
static const wchar_t *BR_WAKE[] = { L"huh... i was asleep", L"five more minutes", L"...what time is it" };
static const wchar_t *BR_PET[] = { L"...thanks.", L"oh.", L"\x2665", L"that's... nice" };
static const wchar_t *BR_WAVE[] = { L"hey.", L"...hi." };
static const wchar_t *BR_HI[] = { L"...hey." };
static const wchar_t *BR_BYE[] = { L"see ya.", L"bye." };
static const wchar_t *BR_ZZZ[] = { L"zzz...", L"..." };
static const wchar_t *BR_WINDOW[] = { L"high up here.", L"don't drop me." };
static const wchar_t *BR_RIDE[] = { L"whoa whoa", L"slow down..." };
static const wchar_t *BR_STARE[] = { L"...what?", L"you're staring." };
static const wchar_t *BR_HOP[] = { L"hup.", L"...okay." };
static const wchar_t *BR_MORNING[] = { L"too early.", L"morning... coffee first" };
static const wchar_t *BR_NIGHT[] = { L"should be asleep.", L"night shift vibes" };
static const wchar_t *BR_COMFORT[] = { L"you okay?", L"hey... you alright?" };
static const wchar_t *BR_TAG[] = { L"...fine. tag.", L"you're it." };
static const wchar_t *BR_CATCH[] = { L"got you.", L"tag." };
static const wchar_t *BR_TAGEND[] = { L"i'm out of breath.", L"okay i give up" };
static const wchar_t *BR_KNOCK[] = { L"ow!!", L"hey!" };
static const wchar_t *BR_HUG[] = { L"...c'mere.", L"hug?" };
static const wchar_t *BR_HUGBACK[] = { L"...\x2665", L"oh. okay." };
static const wchar_t *BR_SHOT[] = { L"ow!!", L"what the-", L"that HURT", L"why..." };
static const wchar_t *BR_SCARED[] = { L"is that a gun??", L"nope.", L"put it down...", L"i just wanna go home" };
static const wchar_t *BR_MOURN[] = { L"...no.", L"hey. get up.", L"come on..." };
static const wchar_t *BR_REVIVE[] = { L"...what happened", L"i'm... okay?", L"ow." };
static const wchar_t *BR_PATCH[] = { L"thanks.", L"better." };
static const wchar_t *GA_IDLE[] = { L"hmph.", L"what are you looking at?", L"don't touch my ears.", L"ugh, boring.", L"i want snacks.", L"my hair is perfect today.", L"fine.", L"...whatever.", L"is anyone even here?", L"this screen is okay i guess", L"hmm." };
static const wchar_t *GA_CLICK[] = { L"hey!", L"don't poke me.", L"rude!", L"what?", L"hmph!" };
static const wchar_t *GA_DRAG[] = { L"put me DOWN.", L"my ears!!", L"excuse me?!", L"ugh!!" };
static const wchar_t *GA_THROWN[] = { L"HEY!!", L"how DARE you", L"AAAA", L"my hair!!" };
static const wchar_t *GA_LAND[] = { L"ow!", L"ugh.", L"my skirt...", L"rude." };
static const wchar_t *GA_GETUP[] = { L"hmph.", L"i'm fine. obviously.", L"never again.", L"...ow." };
static const wchar_t *GA_WAKE[] = { L"wha- i was napping!", L"hmph. awake.", L"five more minutes..." };
static const wchar_t *GA_PET[] = { L"...okay, maybe that's nice.", L"\x2665", L"hmph... fine.", L"don't stop." };
static const wchar_t *GA_WAVE[] = { L"hi.", L"hey." };
static const wchar_t *GA_HI[] = { L"hmph. hi." };
static const wchar_t *GA_BYE[] = { L"bye.", L"later." };
static const wchar_t *GA_ZZZ[] = { L"zzz", L"...mm" };
static const wchar_t *GA_WINDOW[] = { L"nice view.", L"i like it up here." };
static const wchar_t *GA_RIDE[] = { L"whoa!", L"careful!!" };
static const wchar_t *GA_STARE[] = { L"...what?", L"stop staring." };
static const wchar_t *GA_HOP[] = { L"hop!", L"boing." };
static const wchar_t *GA_MORNING[] = { L"morning. ugh.", L"too early..." };
static const wchar_t *GA_NIGHT[] = { L"sleepy...", L"it's late." };
static const wchar_t *GA_COMFORT[] = { L"are you okay?", L"hey... you hurt?" };
static const wchar_t *GA_TAG[] = { L"tag! you're it!", L"catch me if you can." };
static const wchar_t *GA_CATCH[] = { L"got you!", L"tag!" };
static const wchar_t *GA_TAGEND[] = { L"i win. obviously.", L"okay okay i'm tired" };
static const wchar_t *GA_KNOCK[] = { L"HEY!", L"watch it!" };
static const wchar_t *GA_HUG[] = { L"...fine. hug.", L"c'mere." };
static const wchar_t *GA_HUGBACK[] = { L"...\x2665", L"hmph. okay." };
static const wchar_t *GA_SHOT[] = { L"OW!!", L"are you serious?!", L"that hurt!!", L"my dress!!" };
static const wchar_t *GA_SCARED[] = { L"is that a GUN?!", L"no no no", L"put that away!!", L"eek!" };
static const wchar_t *GA_MOURN[] = { L"no...", L"get up!!", L"this isn't funny!" };
static const wchar_t *GA_REVIVE[] = { L"...what happened?", L"ugh, my head", L"hmph. i'm fine." };
static const wchar_t *GA_PATCH[] = { L"thanks.", L"better. i guess." };
static const wchar_t *CI_IDLE[] = { L":3", L"hiii :3", L"hehe", L"box head gang", L"i'm a fox in a box!", L"yay!!", L"boop", L"what are we doing? :3", L"i love it here!!", L"snack time?", L":D", L"wiggle wiggle", L"everyone say hi!!" };
static const wchar_t *CI_CLICK[] = { L"boop! :3", L"hehe hi!", L"eep!", L"hey!! :3", L"what what?" };
static const wchar_t *CI_DRAG[] = { L"wheee!!", L"up up up!", L"my tail!!", L"flying fox!" };
static const wchar_t *CI_THROWN[] = { L"WHEEEE", L"aaaa :3", L"flying!!", L"yippee!!" };
static const wchar_t *CI_LAND[] = { L"oof!", L"hehe ow", L"i'm okay!!", L"boing!" };
static const wchar_t *CI_GETUP[] = { L"again!! :3", L"i'm okay!", L"hehe", L"that was fun!" };
static const wchar_t *CI_WAKE[] = { L"huh? :3", L"i'm up i'm up!", L"mmm... hi" };
static const wchar_t *CI_PET[] = { L"\x2665", L"hehe :3", L"more pls!!", L"\x2665\x2665", L"purr... wait" };
static const wchar_t *CI_WAVE[] = { L"hiii!!", L"hello hello!" };
static const wchar_t *CI_HI[] = { L"hiii :3" };
static const wchar_t *CI_BYE[] = { L"byeee \x2665", L"see you!!" };
static const wchar_t *CI_ZZZ[] = { L"zzz :3", L"mmm..." };
static const wchar_t *CI_WINDOW[] = { L"so high!!", L"look at me!!" };
static const wchar_t *CI_RIDE[] = { L"wheee!", L"faster!!" };
static const wchar_t *CI_STARE[] = { L"hi? :3", L"hehe you're looking at me" };
static const wchar_t *CI_HOP[] = { L"boing!", L"hop hop :3" };
static const wchar_t *CI_MORNING[] = { L"good morning!! :3", L"morning!!" };
static const wchar_t *CI_NIGHT[] = { L"sleepy fox...", L"night night :3" };
static const wchar_t *CI_COMFORT[] = { L"are you okay?? ;-;", L"aww come here" };
static const wchar_t *CI_TAG[] = { L"tag!! you're it :3", L"can't catch me!" };
static const wchar_t *CI_CATCH[] = { L"gotcha!!", L"tag! :3" };
static const wchar_t *CI_TAGEND[] = { L"hehe that was fun!", L"okay i'm tired :3" };
static const wchar_t *CI_KNOCK[] = { L"eep!!", L"bonk!" };
static const wchar_t *CI_HUG[] = { L"hug!!", L"huggies :3" };
static const wchar_t *CI_HUGBACK[] = { L"\x2665", L"hehe \x2665" };
static const wchar_t *CI_SHOT[] = { L"OW!! ;-;", L"eep!!", L"why?? ;-;", L"that hurts!!" };
static const wchar_t *CI_SCARED[] = { L"eep!!", L"scary!!", L"hide!!", L"no shooting!! ;-;" };
static const wchar_t *CI_MOURN[] = { L"no no no ;-;", L"wake up!!", L"...?" };
static const wchar_t *CI_REVIVE[] = { L"i'm back!! :3", L"huh? hi!!", L"what happened? :3" };
static const wchar_t *CI_PATCH[] = { L"thank you!! :3", L"all better!" };
static const wchar_t *EL_IDLE[] = { L"hehe...", L"i'm watching~", L"don't mind me~", L"such a lovely screen~", L"tea time? \x2665", L"how quiet~", L"hm hm hm~", L"so many little windows~", L"what a nice day for it~", L"smile~" };
static const wchar_t *EL_CLICK[] = { L"ara~?", L"careful~", L"hehe, yes?", L"do you need something~?" };
static const wchar_t *EL_DRAG[] = { L"oh my~", L"how bold~", L"put me down, darling~" };
static const wchar_t *EL_THROWN[] = { L"how rude~!", L"hehe~!", L"oh dear~" };
static const wchar_t *EL_LAND[] = { L"my dress~", L"ow~", L"clumsy~" };
static const wchar_t *EL_GETUP[] = { L"how embarrassing~", L"hehe~", L"i'm fine, darling~" };
static const wchar_t *EL_WAKE[] = { L"mm~? awake now~", L"you woke me~" };
static const wchar_t *EL_PET[] = { L"hehe~", L"\x2665", L"how sweet~" };
static const wchar_t *EL_WAVE[] = { L"hello~", L"hi hi~" };
static const wchar_t *EL_HI[] = { L"hello, darling~" };
static const wchar_t *EL_BYE[] = { L"bye bye~", L"see you soon~" };
static const wchar_t *EL_ZZZ[] = { L"zzz~", L"..." };
static const wchar_t *EL_WINDOW[] = { L"a lovely view~", L"up here~" };
static const wchar_t *EL_RIDE[] = { L"wheee~", L"oh my~" };
static const wchar_t *EL_STARE[] = { L"see something you like~?", L"hehe~?" };
static const wchar_t *EL_HOP[] = { L"hop~", L"hehe~" };
static const wchar_t *EL_MORNING[] = { L"good morning~", L"early bird~" };
static const wchar_t *EL_NIGHT[] = { L"the best hours~", L"such a lovely night~" };
static const wchar_t *EL_COMFORT[] = { L"are you hurt~?", L"poor thing~" };
static const wchar_t *EL_TAG[] = { L"catch me~", L"you're it~" };
static const wchar_t *EL_CATCH[] = { L"caught you~", L"tag~" };
static const wchar_t *EL_TAGEND[] = { L"how fun~", L"enough for now~" };
static const wchar_t *EL_KNOCK[] = { L"oof~!", L"how rude~" };
static const wchar_t *EL_HUG[] = { L"come here~", L"a hug~?" };
static const wchar_t *EL_HUGBACK[] = { L"\x2665", L"hehe~" };
static const wchar_t *EL_SHOT[] = { L"ow~!", L"how rude~", L"that stings~", L"my dress~!" };
static const wchar_t *EL_SCARED[] = { L"oh my~", L"how violent~", L"put that away, darling~" };
static const wchar_t *EL_MOURN[] = { L"...oh.", L"not like this~", L"get up, sweetie~" };
static const wchar_t *EL_REVIVE[] = { L"hehe~ i'm back~", L"what happened~?" };
static const wchar_t *EL_PATCH[] = { L"thank you~", L"how kind~" };
static const wchar_t *NN_IDLE[] = { L"huh?", L"where am i", L"the floor is so nice", L"what's going on", L"i forgot", L"hehe... dirt", L"hm?", L"clockwise...", L"is it tuesday", L"pretty lights", L"i like this rock", L"...wait what" };
static const wchar_t *NN_CLICK[] = { L"huh?", L"wh-what?", L"hi?", L"oh. hello", L"?" };
static const wchar_t *NN_DRAG[] = { L"wheee", L"where are we going", L"oh i'm floating", L"huh" };
static const wchar_t *NN_THROWN[] = { L"wooo", L"huh-", L"oh no", L"flying" };
static const wchar_t *NN_LAND[] = { L"ow", L"oh. floor", L"hehe", L"the ground!" };
static const wchar_t *NN_GETUP[] = { L"where was i", L"huh", L"hehe", L"i'm okay" };
static const wchar_t *NN_WAKE[] = { L"huh? who", L"was i asleep", L"oh. hi" };
static const wchar_t *NN_PET[] = { L"oh...", L"\x2665", L"hehe", L"nice" };
static const wchar_t *NN_WAVE[] = { L"hi", L"hello?" };
static const wchar_t *NN_HI[] = { L"huh? hi" };
static const wchar_t *NN_BYE[] = { L"bye...?", L"see you" };
static const wchar_t *NN_ZZZ[] = { L"zzz", L"..." };
static const wchar_t *NN_WINDOW[] = { L"so high", L"i can see everything" };
static const wchar_t *NN_RIDE[] = { L"wheee", L"we're moving" };
static const wchar_t *NN_STARE[] = { L"...hi?", L"huh?" };
static const wchar_t *NN_HOP[] = { L"boing", L"hehe" };
static const wchar_t *NN_MORNING[] = { L"is it morning", L"sun!" };
static const wchar_t *NN_NIGHT[] = { L"is it night", L"stars..." };
static const wchar_t *NN_COMFORT[] = { L"are you okay?", L"huh? you fell" };
static const wchar_t *NN_TAG[] = { L"tag?", L"you're it?" };
static const wchar_t *NN_CATCH[] = { L"got you?", L"tag!" };
static const wchar_t *NN_TAGEND[] = { L"wait what were we doing", L"i forgot the rules" };
static const wchar_t *NN_KNOCK[] = { L"oof", L"huh?!" };
static const wchar_t *NN_HUG[] = { L"hug?", L"oh. hug" };
static const wchar_t *NN_HUGBACK[] = { L"...\x2665", L"hehe" };
static const wchar_t *NN_SHOT[] = { L"ow?", L"huh-", L"that hurt", L"what was that" };
static const wchar_t *NN_SCARED[] = { L"loud!!", L"huh?!", L"what's that" };
static const wchar_t *NN_MOURN[] = { L"huh? wake up", L"...?", L"are you sleeping?" };
static const wchar_t *NN_REVIVE[] = { L"huh? where am i", L"hi again" };
static const wchar_t *NN_PATCH[] = { L"oh. thanks", L"nice" };

typedef struct {
    const wchar_t *name;
    int set;
    Lines idle, click, drag, thrown, land, getup, wake, pet, wave, hi, bye, zzz, window, ride, stare, hop, morning, night,
          comfort, tag, catch_, tagend, knock, hug, hugback, shot, scared, mourn, revive, patch;
} CharDef;

#define CHAR_LINES(P) LN(P##_IDLE), LN(P##_CLICK), LN(P##_DRAG), LN(P##_THROWN), LN(P##_LAND), LN(P##_GETUP), LN(P##_WAKE), \
    LN(P##_PET), LN(P##_WAVE), LN(P##_HI), LN(P##_BYE), LN(P##_ZZZ), LN(P##_WINDOW), LN(P##_RIDE), LN(P##_STARE), LN(P##_HOP), \
    LN(P##_MORNING), LN(P##_NIGHT), LN(P##_COMFORT), LN(P##_TAG), LN(P##_CATCH), LN(P##_TAGEND), LN(P##_KNOCK), LN(P##_HUG), LN(P##_HUGBACK), \
    LN(P##_SHOT), LN(P##_SCARED), LN(P##_MOURN), LN(P##_REVIVE), LN(P##_PATCH)

/* ============================================================ Trey: lowercase, plain, a developer; talks like his discord messages */
static const wchar_t *TR_IDLE[] = { L"bro", L"i'm so bored", L"why is it like this", L"where are they", L"wait what", L"i dont even know", L"ok", L"like", L"i know right bro", L"lets just watch something", L"genuinely an ad every 30 seconds", L"why is there no audio", L"bro i'm lazy", L"i dont feel like it", L"what time is it", L"its like 10pm for you right", L"hold on", L"did i save that", L"why wont it work", L"it worked like 5 minutes ago", L"who broke this", L"bro my code is so bad", L"i'll fix it later", L"one sec", L"i need to push this", L"why is my commit like 40 files", L"rip", L"i'm hungry", L"dont check my other repos tho lol", L"div", L"holy", L"wait nvm", L"what even is this error", L"bro its 2am", L"i should sleep", L"whatever i can just do it myself", L"a lot of times bro", L"lol", L"this is taking forever", L"fr", L"no way", L"its fine" };
static const wchar_t *TR_CLICK[] = { L"bro", L"what", L"stop lol", L"ow", L"why", L"what do you want", L"my finger slipped", L"hey", L"dude", L"bro stop", L"ok that hurt", L"im busy", L"what is it" };
static const wchar_t *TR_DRAG[] = { L"bro put me down", L"bro what", L"wait wait wait", L"why", L"dude", L"let go", L"this is so dumb", L"where are you taking me", L"bro i'm working", L"ok ok ok" };
static const wchar_t *TR_THROWN[] = { L"BRO", L"AAAA", L"WHY", L"holy", L"dude no", L"rip", L"WAIT", L"oh no" };
static const wchar_t *TR_LAND[] = { L"ow", L"bro", L"ok that hurt", L"why", L"my back", L"rip", L"dude", L"i felt that" };
static const wchar_t *TR_GETUP[] = { L"ok i'm good", L"im fine", L"that hurt lol", L"bro why", L"ok", L"i'm up", L"whatever" };
static const wchar_t *TR_WAKE[] = { L"wait what", L"huh", L"what time is it", L"how long was i out", L"i'm up", L"bro", L"ok i'm awake" };
static const wchar_t *TR_PET[] = { L"ok that's nice", L"lol thanks", L"bro", L"hhahah", L"ok", L"thats kinda nice", L"dont stop", L"aw" };
static const wchar_t *TR_WAVE[] = { L"yo", L"hey", L"sup", L"hi guys" };
static const wchar_t *TR_HI[] = { L"yo", L"hey guys", L"sup", L"ok i'm here", L"hey" };
static const wchar_t *TR_BYE[] = { L"ok bye", L"rip", L"gn", L"later", L"i'm out" };
static const wchar_t *TR_ZZZ[] = { L"zzz", L"mmm", L"...", L"zzz bro" };
static const wchar_t *TR_WINDOW[] = { L"i'm up here lol", L"nice view", L"bro look", L"high up", L"this is my window now" };
static const wchar_t *TR_RIDE[] = { L"bro this is fast", L"wait slow down", L"lol", L"this is dumb" };
static const wchar_t *TR_STARE[] = { L"bro?", L"what", L"you need something", L"why are you looking at me", L"lol what" };
static const wchar_t *TR_HOP[] = { L"bro", L"lol", L"ok", L"wait", L"here we go" };
static const wchar_t *TR_MORNING[] = { L"morning", L"ugh its early", L"gm guys", L"i need coffee" };
static const wchar_t *TR_NIGHT[] = { L"its so late", L"bro its 12am", L"why am i still awake", L"i should sleep", L"its midnight" };
static const wchar_t *TR_COMFORT[] = { L"you good?", L"bro you ok", L"its fine", L"rip", L"its ok dude" };
static const wchar_t *TR_TAG[] = { L"ur it", L"catch me", L"tag lol", L"you're slow" };
static const wchar_t *TR_CATCH[] = { L"got you", L"tag", L"ur it bro", L"too easy" };
static const wchar_t *TR_TAGEND[] = { L"ok i'm done", L"bro i'm tired", L"ok that was fun", L"gg" };
static const wchar_t *TR_KNOCK[] = { L"bro", L"ow", L"watch it", L"hey", L"my bad" };
static const wchar_t *TR_HUG[] = { L"come here lol", L"bro group hug", L"hug", L"ok" };
static const wchar_t *TR_HUGBACK[] = { L"ok thanks", L"aw", L"lol", L"bro" };
static const wchar_t *TR_SHOT[] = { L"BRO", L"ow why", L"what the", L"stop", L"dude stop", L"WHY", L"ow" };
static const wchar_t *TR_SCARED[] = { L"bro stop", L"wait wait", L"no", L"dude what", L"this is not ok" };
static const wchar_t *TR_MOURN[] = { L"no way", L"bro...", L"wake up", L"rip", L"not like this", L"dude" };
static const wchar_t *TR_REVIVE[] = { L"wait what happened", L"i'm back", L"ow", L"huh", L"ok i'm up" };
static const wchar_t *TR_PATCH[] = { L"thanks bro", L"ok thanks", L"appreciate it", L"ty" };

/* ============================================================ Circuit: lowercase, chill, a doom modder who plays chess; caps when something is wrong */
static const wchar_t *CT_IDLE[] = { L"man why do i feel like i drank an entire queen bottle rn", L"i lowkey love me some project brutality", L"brutal doom is the best mod and i will not be taking questions", L"wait is it my move", L"bro i just need one more mod", L"why is this wad crashing", L"i should stop modding and sleep", L"you left your queen undefended", L"free lunch bro", L"who touched my load order", L"one more map", L"hold on i'm testing something", L"lowkey the pistol start is the best way to play", L"my visor is not a blindfold btw", L"i can see fine", L"did anyone check moddb", L"chess time?", L"bro this bandage itches", L"i'm just vibing", L"gg", L"hmm", L"wait what was i doing" };
static const wchar_t *CT_CLICK[] = { L"bro", L"what", L"hey", L"ow", L"stop lol", L"why", L"you good?", L"i can see you btw", L"that's my bad arm", L"dude" };
static const wchar_t *CT_DRAG[] = { L"bro put me down", L"wait wait", L"where are we going", L"this is not in my load order", L"dude", L"let go lol", L"i can't even see where we're going", L"ok ok ok" };
static const wchar_t *CT_THROWN[] = { L"BRO", L"AAAA", L"WAIT", L"HOLY", L"DUDE NO", L"oh no", L"WHY" };
static const wchar_t *CT_LAND[] = { L"ow", L"bro", L"ok that hurt", L"why", L"my arm", L"i felt that", L"free lunch for the floor" };
static const wchar_t *CT_GETUP[] = { L"i'm good", L"ok i'm fine", L"that hurt lol", L"bro why", L"ok", L"i'm up" };
static const wchar_t *CT_WAKE[] = { L"huh", L"wait what", L"is it my move", L"how long was i out", L"i'm up", L"bro" };
static const wchar_t *CT_PET[] = { L"ok that's nice", L"lol thanks", L"bro", L"lowkey that's kinda nice", L"aw", L"dont stop" };
static const wchar_t *CT_WAVE[] = { L"yo", L"hey", L"sup", L"hi" };
static const wchar_t *CT_HI[] = { L"yo", L"hey guys", L"sup", L"ok i'm here" };
static const wchar_t *CT_BYE[] = { L"later", L"gn", L"ok bye", L"i'm out" };
static const wchar_t *CT_ZZZ[] = { L"zzz", L"mmm", L"...", L"zzz bro" };
static const wchar_t *CT_WINDOW[] = { L"nice view", L"bro look", L"high up", L"this is my window now" };
static const wchar_t *CT_RIDE[] = { L"bro this is fast", L"wait slow down", L"lol" };
static const wchar_t *CT_STARE[] = { L"bro?", L"what", L"you need something", L"lol what" };
static const wchar_t *CT_HOP[] = { L"bro", L"lol", L"ok", L"here we go" };
static const wchar_t *CT_MORNING[] = { L"morning", L"ugh its early", L"i need coffee", L"gm" };
static const wchar_t *CT_NIGHT[] = { L"its so late", L"one more map then sleep", L"bro its midnight" };
static const wchar_t *CT_COMFORT[] = { L"you good?", L"its fine", L"its ok dude", L"you left your queen undefended but we move" };
static const wchar_t *CT_TAG[] = { L"ur it", L"catch me", L"tag lol", L"you're slow" };
static const wchar_t *CT_CATCH[] = { L"got you", L"tag", L"ur it bro", L"free lunch" };
static const wchar_t *CT_TAGEND[] = { L"ok i'm done", L"bro i'm tired", L"ok that was fun", L"gg" };
static const wchar_t *CT_KNOCK[] = { L"bro", L"ow", L"watch it", L"my bad" };
static const wchar_t *CT_HUG[] = { L"come here lol", L"group hug", L"hug", L"ok" };
static const wchar_t *CT_HUGBACK[] = { L"ok thanks", L"aw", L"lol", L"bro" };
static const wchar_t *CT_SHOT[] = { L"BRO", L"ow why", L"what the", L"stop", L"DUDE STOP", L"WHY" };
static const wchar_t *CT_SCARED[] = { L"bro stop", L"wait wait", L"no", L"this is not ok", L"DO NOT DO THAT" };
static const wchar_t *CT_MOURN[] = { L"no way", L"bro...", L"wake up", L"not like this", L"worst mistake of my life" };
static const wchar_t *CT_REVIVE[] = { L"wait what happened", L"i'm back", L"ow", L"huh", L"ok i'm up" };
static const wchar_t *CT_PATCH[] = { L"thanks bro", L"ok thanks", L"appreciate it", L"ty" };

/* ============================================================ Pierre: sleepy and slow, "..." everywhere, says bonjour, loves sandwiches and emulating games */
static const wchar_t *PE_IDLE[] = { L"im bored...", L"im going to emulate some games", L"bonjour", L"im hungry for some sandwich...", L"i know what we're going to do today!", L"hmmm...", L"what should we do...", L"i could go for a sandwich", L"maybe a nap...", L"bonjour bonjour", L"i wonder if the emulator works", L"its so quiet...", L"im bored... again", L"sandwich time?", L"oh... hello there", L"mmm... nothing to do", L"i think i'll just stand here", L"a little emulation never hurt anyone" };
static const wchar_t *PE_CLICK[] = { L"hm?", L"oh... bonjour", L"yes?", L"hehe...", L"what is it...", L"poke...", L"mm?", L"that tickles a little" };
static const wchar_t *PE_DRAG[] = { L"oh... im floating", L"bonjour from up here", L"where are we going...", L"this is fine...", L"wheee... slowly", L"mm... okay" };
static const wchar_t *PE_THROWN[] = { L"oh no", L"AAAA", L"non non non", L"wait...", L"bonjour?!", L"ohhh" };
static const wchar_t *PE_LAND[] = { L"oof...", L"ow... bonjour", L"that was... something", L"my fluff...", L"mm... ow" };
static const wchar_t *PE_GETUP[] = { L"im okay...", L"just a little fluffy dust", L"ok... up", L"bonjour again" };
static const wchar_t *PE_WAKE[] = { L"hm? oh...", L"five more minutes...", L"bonjour...", L"i was dreaming of sandwiches" };
static const wchar_t *PE_PET[] = { L"oh... thats nice", L"mmm... fluffy", L"hehe...", L"more please...", L"bonjour friend" };
static const wchar_t *PE_WAVE[] = { L"bonjour", L"hello...", L"hi hi" };
static const wchar_t *PE_HI[] = { L"bonjour", L"oh hello", L"i know what we're going to do today!" };
static const wchar_t *PE_BYE[] = { L"au revoir", L"bye bye...", L"see you..." };
static const wchar_t *PE_ZZZ[] = { L"zzz...", L"mmm... sandwich...", L"zzz" };
static const wchar_t *PE_WINDOW[] = { L"nice view...", L"bonjour from up here", L"i live here now" };
static const wchar_t *PE_RIDE[] = { L"wheee... slow down", L"oh... this is fast", L"mm... ok" };
static const wchar_t *PE_STARE[] = { L"...bonjour?", L"hm?", L"do you want a sandwich", L"you're staring..." };
static const wchar_t *PE_HOP[] = { L"hup...", L"here we go", L"oh..." };
static const wchar_t *PE_MORNING[] = { L"bonjour! its morning", L"good morning... sandwich?", L"mm... morning" };
static const wchar_t *PE_NIGHT[] = { L"its late... bonjour goodnight", L"im sleepy...", L"time for bed..." };
static const wchar_t *PE_COMFORT[] = { L"its okay... have a sandwich", L"there there...", L"bonjour... its alright" };
static const wchar_t *PE_TAG[] = { L"catch me... slowly", L"tag...", L"youre it" };
static const wchar_t *PE_CATCH[] = { L"got you... eventually", L"tag!", L"youre it..." };
static const wchar_t *PE_TAGEND[] = { L"ok... im tired", L"that was fun...", L"time for a sandwich" };
static const wchar_t *PE_KNOCK[] = { L"oh... sorry", L"oof", L"bonjour?" };
static const wchar_t *PE_HUG[] = { L"come here... fluffy hug", L"hug...", L"group hug..." };
static const wchar_t *PE_HUGBACK[] = { L"mmm... thanks", L"aw...", L"bonjour" };
static const wchar_t *PE_SHOT[] = { L"ow...", L"why...", L"non", L"ouch..." };
static const wchar_t *PE_SCARED[] = { L"oh no...", L"please stop...", L"non non" };
static const wchar_t *PE_MOURN[] = { L"oh no...", L"wake up...", L"bonjour...? please", L"...no" };
static const wchar_t *PE_REVIVE[] = { L"oh... hello again", L"im back...", L"bonjour...", L"what did i miss" };
static const wchar_t *PE_PATCH[] = { L"merci...", L"thank you...", L"oh thanks" };

/* ============================================================ Rock: cheerful, polite exclamations, endlessly plugs his own OS "RockOS" (which is not good) */
static const wchar_t *RK_IDLE[] = { L"Atleast RockOS is better then this!", L"You know, Plaayerz's OS isn't that good!", L"This is worse then the time i had to deal with Wiztale!", L"I know RockOS Slate 1.10 isn't out yet, but it will be soon!", L"RockOS is the best OS ever, you should try it!", L"Have you heard about RockOS?", L"RockOS never crashes! ...well, almost never!", L"I'm working on RockOS right now!", L"Windows? Mac? Linux? RockOS beats them all!", L"RockOS Slate is going to change everything!", L"Somebody told me RockOS is bad. They're wrong!", L"Did i mention RockOS?", L"RockOS boots in only... a few minutes! That's fast!", L"One day everyone will use RockOS!", L"I'll fix that RockOS bug later!", L"Plaayerz's OS could never!", L"Wiztale was a nightmare, but RockOS is perfect!", L"It's cold in here, good thing RockOS is hot!" };
static const wchar_t *RK_CLICK[] = { L"Hey! That's not in RockOS!", L"Please don't, i'm busy with RockOS!", L"Ow! RockOS would never let you do that!", L"What is it?", L"Hm? Want to try RockOS?", L"Stop it! I'm compiling!", L"Hey!" };
static const wchar_t *RK_DRAG[] = { L"Put me down! I have a RockOS update!", L"Wait, my RockOS files!", L"This is worse then Wiztale!", L"Where are we going?!", L"Careful, my parka!" };
static const wchar_t *RK_THROWN[] = { L"AAAA!", L"RockOS can't save me!", L"This is worse then Wiztale!", L"WAIT!", L"Not the boots!" };
static const wchar_t *RK_LAND[] = { L"Ow! RockOS would've caught me!", L"Ouch!", L"That's a bug!", L"My parka!", L"Ow, i'm okay!" };
static const wchar_t *RK_GETUP[] = { L"I'm okay! RockOS makes me tough!", L"Phew, i'm fine!", L"That was nothing!", L"Okay, back to RockOS!" };
static const wchar_t *RK_WAKE[] = { L"I was dreaming about RockOS!", L"Huh? Is RockOS done?", L"Five more minutes of coding!", L"Oh! I'm up!" };
static const wchar_t *RK_PET[] = { L"Aw, thanks!", L"That's nice! Almost as nice as RockOS!", L"Hehe!", L"You're a RockOS fan, right?", L"Thank you!" };
static const wchar_t *RK_WAVE[] = { L"Hi! Try RockOS!", L"Hello!", L"Hey there!" };
static const wchar_t *RK_HI[] = { L"Hi! Have you heard of RockOS?", L"Hello everyone!", L"I'm here! RockOS is here too!" };
static const wchar_t *RK_BYE[] = { L"Bye! Try RockOS!", L"See you!", L"Goodbye!" };
static const wchar_t *RK_ZZZ[] = { L"zzz... RockOS...", L"zzz", L"mmm... Slate 1.10..." };
static const wchar_t *RK_WINDOW[] = { L"Nice view! RockOS has nice views too!", L"I can see my house from here!", L"Up high!" };
static const wchar_t *RK_RIDE[] = { L"Wow, faster then RockOS boots!", L"Slow down!", L"Whee!" };
static const wchar_t *RK_STARE[] = { L"Is something wrong with my RockOS?", L"Why are you staring?", L"Do you want a RockOS demo?" };
static const wchar_t *RK_HOP[] = { L"Hup!", L"Here goes!", L"Okay!" };
static const wchar_t *RK_MORNING[] = { L"Good morning! Time for RockOS!", L"It's so early!", L"Morning!" };
static const wchar_t *RK_NIGHT[] = { L"It's late, but RockOS never sleeps!", L"I should sleep...", L"Just one more commit!" };
static const wchar_t *RK_COMFORT[] = { L"It's okay! RockOS will help!", L"Don't worry!", L"It's fine, it's fine!" };
static const wchar_t *RK_TAG[] = { L"You're it!", L"Catch me!", L"Tag!" };
static const wchar_t *RK_CATCH[] = { L"Got you!", L"Tag, you're it!", L"Too slow, even for Plaayerz's OS!" };
static const wchar_t *RK_TAGEND[] = { L"Okay, i'm tired!", L"That was fun!", L"Back to RockOS now!" };
static const wchar_t *RK_KNOCK[] = { L"Hey, watch it!", L"Ow!", L"Sorry!" };
static const wchar_t *RK_HUG[] = { L"Come here!", L"Group hug!", L"Hug! It's cold!" };
static const wchar_t *RK_HUGBACK[] = { L"Thanks!", L"Aw!", L"Warm!" };
static const wchar_t *RK_SHOT[] = { L"Ow! Why?!", L"Stop it!", L"That's not in RockOS!", L"Hey!" };
static const wchar_t *RK_SCARED[] = { L"Please stop!", L"Wait, wait!", L"This is worse then Wiztale!" };
static const wchar_t *RK_MOURN[] = { L"No...", L"Wake up!", L"RockOS can't fix this...", L"Please..." };
static const wchar_t *RK_REVIVE[] = { L"Huh? What happened?", L"I'm back!", L"Ow...", L"Did RockOS crash?" };
static const wchar_t *RK_PATCH[] = { L"Thanks! Like a RockOS patch!", L"Thank you!", L"Much better!" };

/* ============================================================ Kai: a protogen, mixes English / Japanese / Chinese, mentions getting Spawnsaken, neutral on the X drama */
static const wchar_t *KA_IDLE[] = { L"Well, as you might know, I am great on English but also, 日本語の素晴らしいところです", L"中文是我的老师教我的。", L"日本語、話せますよ！", L"Well, as you might you know that, I speak a few languages", L"I got Spawnsaken once. Long story.", L"Spawnsaken again... classic.", L"The drama on X? I'm neutral, honestly.", L"Not my business, I stay neutral about the X drama.", L"你好！今天怎么样？", L"今日はいい天気ですね", L"My English is great, mostly.", L"Sometimes I mix languages, sorry... すみません", L"Spawnsaken happens to the best of us.", L"我的老师很厉害。", L"I'm a protogen, by the way. The visor is real.", L"ちょっと疲れた...", L"Well, I have opinions. Neutral ones.", L"How do you say this in Chinese? 我知道！" };
static const wchar_t *KA_CLICK[] = { L"Hm? こんにちは", L"你好？", L"Yes? How can I help?", L"Please don't poke the visor.", L"あっ！", L"Ow, careful with the ears!", L"What do you need?" };
static const wchar_t *KA_DRAG[] = { L"Wait, 待って！", L"Put me down, please!", L"えっ、どこへ？", L"This is worse then Spawnsaken!", L"我的耳朵！" };
static const wchar_t *KA_THROWN[] = { L"うわあ！", L"啊啊啊！", L"AAAA!", L"Not again!", L"Spawnsaken!" };
static const wchar_t *KA_LAND[] = { L"いたい...", L"Ow! 好痛！", L"That hurt, honestly.", L"My ears...", L"Ouch, mostly fine." };
static const wchar_t *KA_GETUP[] = { L"大丈夫です！", L"我没事！", L"I'm fine, I'm fine.", L"Okay, back up." };
static const wchar_t *KA_WAKE[] = { L"ん...？", L"Huh? 怎么了？", L"Five more minutes...", L"Oh, good morning. おはよう" };
static const wchar_t *KA_PET[] = { L"Thank you! ありがとう", L"谢谢！", L"Mm, that's nice.", L"The fluff is real, yes.", L"Hehe." };
static const wchar_t *KA_WAVE[] = { L"こんにちは！", L"你好！", L"Hello!" };
static const wchar_t *KA_HI[] = { L"Hello, everyone! みなさん、こんにちは", L"大家好！", L"Hi, I'm Kai." };
static const wchar_t *KA_BYE[] = { L"さようなら！", L"再见！", L"Goodbye!" };
static const wchar_t *KA_ZZZ[] = { L"zzz... 眠い...", L"mmm... 好困...", L"zzz" };
static const wchar_t *KA_WINDOW[] = { L"いい眺め！", L"风景很好。", L"Nice view up here." };
static const wchar_t *KA_RIDE[] = { L"速い！", L"太快了！", L"Whoa, slow down!" };
static const wchar_t *KA_STARE[] = { L"Is something on my visor?", L"何ですか？", L"你在看什么？" };
static const wchar_t *KA_HOP[] = { L"よいしょ！", L"走吧！", L"Here we go." };
static const wchar_t *KA_MORNING[] = { L"おはようございます！", L"早上好！", L"Good morning!" };
static const wchar_t *KA_NIGHT[] = { L"おやすみなさい", L"晚安。", L"It's late, honestly." };
static const wchar_t *KA_COMFORT[] = { L"大丈夫、大丈夫", L"没关系的。", L"It's okay, really." };
static const wchar_t *KA_TAG[] = { L"鬼ごっこ！", L"来追我吧！", L"Tag, you're it!" };
static const wchar_t *KA_CATCH[] = { L"つかまえた！", L"抓到你了！", L"Got you!" };
static const wchar_t *KA_TAGEND[] = { L"疲れた...", L"好累...", L"That was fun!" };
static const wchar_t *KA_KNOCK[] = { L"あっ、ごめん！", L"对不起！", L"Oops, sorry." };
static const wchar_t *KA_HUG[] = { L"ハグしよう！", L"抱一下！", L"Group hug!" };
static const wchar_t *KA_HUGBACK[] = { L"ありがとう", L"谢谢", L"Aw, thanks." };
static const wchar_t *KA_SHOT[] = { L"痛い！", L"好痛！", L"Ow! Why?!", L"やめて！" };
static const wchar_t *KA_SCARED[] = { L"やめて、お願い！", L"请不要！", L"Please stop!" };
static const wchar_t *KA_MOURN[] = { L"そんな...", L"不会吧...", L"No... wake up." };
static const wchar_t *KA_REVIVE[] = { L"あれ...？", L"我回来了。", L"Huh? What happened?" };
static const wchar_t *KA_PATCH[] = { L"ありがとう！", L"谢谢你！", L"Thank you!" };

/* ============================================================ Playerz: casual, no punctuation, CEO of DEXOS; talks about Rock (RockOS) and AI stuff */
static const wchar_t *PZ_IDLE[] = { L"It knows warrior cats", L"It knows niche fandoms", L"It got it correct", L"Singus made it", L"Who's that", L"Is that their kid", L"Rock thinks RockOS is the best OS ever", L"I asked the AI about RockOS and it was honest", L"The AI said RockOS is... interesting", L"DEXOS is better than RockOS", L"Rock told me about RockOS again", L"The AI knows more fandoms than me", L"I should ask the AI about this", L"The AI wrote half of this", L"Rock, no", L"AI can't fix RockOS", L"See", L"a", L"Rock has a new update for RockOS apparently", L"Is the AI actually smart or is it just guessing", L"Rock asked the AI to review RockOS. It went quiet", L"I'm too tired to write dialogue so the AI can do it", L"The AI got the cat one right too", L"CEO of DEXOS, that's me" };
static const wchar_t *PZ_CLICK[] = { L"What", L"Hm", L"Don't poke the cat", L"Hello", L"Yes", L"Who's that", L"See" };
static const wchar_t *PZ_DRAG[] = { L"Put me down", L"Wait, my crown", L"The cat is falling", L"Where are we going", L"Rock did this" };
static const wchar_t *PZ_THROWN[] = { L"AAAA", L"The cat", L"Not my crown", L"WAIT", L"Rock!" };
static const wchar_t *PZ_LAND[] = { L"Ow", L"My crown", L"The cat landed better than me", L"Ow ow", L"I'm fine" };
static const wchar_t *PZ_GETUP[] = { L"I'm good", L"Okay", L"My daisies", L"Alright" };
static const wchar_t *PZ_WAKE[] = { L"Huh", L"I was dreaming about RockOS", L"Who's that", L"Five more minutes" };
static const wchar_t *PZ_PET[] = { L"Thanks", L"That's nice", L"The cat likes it too", L"Okay" };
static const wchar_t *PZ_WAVE[] = { L"Hey", L"Hello", L"Sup" };
static const wchar_t *PZ_HI[] = { L"Hey, it's Playerz", L"Hello", L"I'm here" };
static const wchar_t *PZ_BYE[] = { L"Bye", L"See you", L"Later" };
static const wchar_t *PZ_ZZZ[] = { L"zzz", L"mmm", L"zzz RockOS" };
static const wchar_t *PZ_WINDOW[] = { L"Nice view", L"I can see the cat from here", L"High up" };
static const wchar_t *PZ_RIDE[] = { L"Fast", L"Slow down", L"Okay" };
static const wchar_t *PZ_STARE[] = { L"Who's that", L"What", L"Is that their kid" };
static const wchar_t *PZ_HOP[] = { L"Hup", L"Okay", L"Here" };
static const wchar_t *PZ_MORNING[] = { L"Morning", L"Too early", L"I need to ask the AI something" };
static const wchar_t *PZ_NIGHT[] = { L"It's late", L"I'm too tired", L"Rock is still talking about RockOS" };
static const wchar_t *PZ_COMFORT[] = { L"You good", L"It's fine", L"It happens" };
static const wchar_t *PZ_TAG[] = { L"You're it", L"Catch me", L"Tag" };
static const wchar_t *PZ_CATCH[] = { L"Got you", L"Tag", L"You're it" };
static const wchar_t *PZ_TAGEND[] = { L"I'm tired", L"That was fun", L"Okay" };
static const wchar_t *PZ_KNOCK[] = { L"Hey", L"Ow", L"Sorry" };
static const wchar_t *PZ_HUG[] = { L"Come here", L"Group hug", L"Hug" };
static const wchar_t *PZ_HUGBACK[] = { L"Thanks", L"Okay", L"Nice" };
static const wchar_t *PZ_SHOT[] = { L"Ow", L"Hey", L"Why", L"Stop" };
static const wchar_t *PZ_SCARED[] = { L"Stop", L"Wait", L"No" };
static const wchar_t *PZ_MOURN[] = { L"No", L"Wake up", L"Rock, help" };
static const wchar_t *PZ_REVIVE[] = { L"What happened", L"I'm back", L"Ow" };
static const wchar_t *PZ_PATCH[] = { L"Thanks", L"Appreciate it", L"Okay" };

/* ============================================================ Dew: a black chess rook with legs; blunt and rude, lowercase; "please go away", "dumbass", brags about his aura */
static const wchar_t *DW_IDLE[] = { L"what the hell are you doing dumbass", L"please go away", L"they call me dew, the best auraful trust me.", L"i have so much aura it's unreal", L"rooks are the best piece, fight me", L"i can only move in straight lines and i still win", L"go away", L"aura check: passed", L"dumbass", L"what are you looking at", L"don't talk to me", L"i'm the best, trust me", L"my aura is better than yours", L"talk to me when you have aura", L"ugh", L"stop staring", L"i'm a rook, i move in straight lines, don't touch me", L"purple is the best color, fight me", L"who let you in here", L"aura. just aura.", L"i'm busy being auraful", L"leave me alone" };
static const wchar_t *DW_CLICK[] = { L"what the hell are you doing dumbass", L"go away", L"don't touch the rook", L"what", L"ugh", L"please go away" };
static const wchar_t *DW_DRAG[] = { L"what the hell are you doing dumbass", L"put me down", L"please go away", L"i swear", L"not the battlements" };
static const wchar_t *DW_THROWN[] = { L"DUMBASS", L"WHAT THE HELL", L"AAAA", L"PUT ME DOWN", L"MY AURA" };
static const wchar_t *DW_LAND[] = { L"ow, dumbass", L"my paint", L"my aura", L"ow", L"that hurt" };
static const wchar_t *DW_GETUP[] = { L"i'm fine", L"whatever", L"still auraful", L"ugh" };
static const wchar_t *DW_WAKE[] = { L"what", L"go away", L"five more minutes", L"who woke me" };
static const wchar_t *DW_PET[] = { L"...fine", L"don't tell anyone", L"ok that's nice", L"please go away... no wait", L"mm" };
static const wchar_t *DW_WAVE[] = { L"sup", L"what", L"hey" };
static const wchar_t *DW_HI[] = { L"they call me dew", L"it's dew", L"yeah it's me" };
static const wchar_t *DW_BYE[] = { L"finally", L"bye", L"go away" };
static const wchar_t *DW_ZZZ[] = { L"zzz", L"mmm", L"zzz aura" };
static const wchar_t *DW_WINDOW[] = { L"nice view", L"better than you", L"this is mine now" };
static const wchar_t *DW_RIDE[] = { L"too fast", L"slow down", L"dumbass" };
static const wchar_t *DW_STARE[] = { L"what", L"what are you looking at", L"please go away" };
static const wchar_t *DW_HOP[] = { L"hup", L"ugh", L"fine" };
static const wchar_t *DW_MORNING[] = { L"too early", L"ugh", L"morning, i guess" };
static const wchar_t *DW_NIGHT[] = { L"it's late", L"aura needs sleep", L"go away, i'm tired" };
static const wchar_t *DW_COMFORT[] = { L"you ok?", L"it's fine", L"don't cry, dumbass" };
static const wchar_t *DW_TAG[] = { L"you're it", L"catch me", L"tag" };
static const wchar_t *DW_CATCH[] = { L"got you", L"tag", L"too slow" };
static const wchar_t *DW_TAGEND[] = { L"i'm done", L"tired", L"that was fine" };
static const wchar_t *DW_KNOCK[] = { L"watch it", L"hey", L"dumbass" };
static const wchar_t *DW_HUG[] = { L"...fine", L"ugh, hug", L"okay" };
static const wchar_t *DW_HUGBACK[] = { L"ok", L"thanks", L"hm" };
static const wchar_t *DW_SHOT[] = { L"WHAT THE HELL", L"ow", L"stop it", L"dumbass" };
static const wchar_t *DW_SCARED[] = { L"stop", L"please go away", L"no" };
static const wchar_t *DW_MOURN[] = { L"no way", L"wake up", L"not like this", L"hey" };
static const wchar_t *DW_REVIVE[] = { L"what the hell happened", L"i'm back", L"ow", L"ugh" };
static const wchar_t *DW_PATCH[] = { L"thanks", L"ok thanks", L"fine, thanks" };

/* ============================================================ Maxi: Swedish + English, trains (Slussen, T-centralen), chess (schack), 音MADs, Rauru */
static const wchar_t *MX_IDLE[] = { L"Hallå!", L"Have you heard of 音MADs?", L"Slussen, T-centralen, Västra Skogen... which station was it again?", L"Ärligt talat, I think Rauru's cool.", L"Schack... My favorite game!", L"Geez, what time is it?", L"Tjena!", L"Fika time?", L"Usch, it's so cold", L"Hmm, which train was I on?", L"Ärligt talat, I'm tired", L"I should make an 音MAD", L"Oj, I forgot something", L"Is it Tuesday already?", L"Schack? Anyone?", L"T-centralen... no wait, Slussen", L"Mm, I want kanelbullar", L"Rauru is pretty cool, honestly" };
static const wchar_t *MX_CLICK[] = { L"Hallå?", L"Aj!", L"Oj!", L"What is it?", L"Hej!", L"Hm?", L"Geez, careful" };
static const wchar_t *MX_DRAG[] = { L"Aj!- put me down!", L"Oj oj oj", L"Where are we going?", L"Geez, not so high!", L"Usch!" };
static const wchar_t *MX_THROWN[] = { L"AAAA!", L"Aj aj aj!", L"Oj!", L"NOT AGAIN!", L"Usch!" };
static const wchar_t *MX_LAND[] = { L"Aj!- I think I got hurt...", L"Ow, aj!", L"Usch, that hurt", L"My hoodie...", L"Aj, my back" };
static const wchar_t *MX_GETUP[] = { L"I'm okay!", L"Aj, but okay", L"Ärligt talat, I'm fine", L"Okay, okay" };
static const wchar_t *MX_WAKE[] = { L"Huh? Geez, what time is it?", L"Hallå?", L"Five more minutes...", L"Oj, I fell asleep" };
static const wchar_t *MX_PET[] = { L"Aw, tack!", L"Hehe, thanks", L"Mm, that's nice", L"Ärligt talat, that's really nice" };
static const wchar_t *MX_WAVE[] = { L"Hallå!", L"Hej!", L"Tjena!" };
static const wchar_t *MX_HI[] = { L"Hallå! It's Maxi", L"Hej hej!", L"Have you heard of 音MADs?" };
static const wchar_t *MX_BYE[] = { L"Hej då!", L"See you!", L"Vi ses!" };
static const wchar_t *MX_ZZZ[] = { L"zzz... schack...", L"mmm... T-centralen...", L"zzz" };
static const wchar_t *MX_WINDOW[] = { L"Nice view!", L"Fin utsikt!", L"I can see the station from here" };
static const wchar_t *MX_RIDE[] = { L"Faster than the tunnelbana!", L"Oj, slow down!", L"Whee!" };
static const wchar_t *MX_STARE[] = { L"Hm? Do I have something on my face?", L"Hallå?", L"What?" };
static const wchar_t *MX_HOP[] = { L"Hopp!", L"Oj!", L"Okay!" };
static const wchar_t *MX_MORNING[] = { L"God morgon!", L"Geez, so early", L"Morning!" };
static const wchar_t *MX_NIGHT[] = { L"God natt...", L"Geez, what time is it?", L"I'm sleepy" };
static const wchar_t *MX_COMFORT[] = { L"Det ordnar sig", L"It's okay", L"Don't worry!" };
static const wchar_t *MX_TAG[] = { L"Du är it!", L"Catch me!", L"Tag!" };
static const wchar_t *MX_CATCH[] = { L"Fångad!", L"Tag!", L"Got you!" };
static const wchar_t *MX_TAGEND[] = { L"Usch, I'm tired", L"That was fun!", L"Okay, enough" };
static const wchar_t *MX_KNOCK[] = { L"Aj!", L"Oj, sorry!", L"Hey!" };
static const wchar_t *MX_HUG[] = { L"Kram!", L"Group hug!", L"Come here!" };
static const wchar_t *MX_HUGBACK[] = { L"Tack!", L"Aw!", L"Warm!" };
static const wchar_t *MX_SHOT[] = { L"AJ!", L"Why?!", L"Usch, stop!", L"Oj!" };
static const wchar_t *MX_SCARED[] = { L"Please stop!", L"Oj oj oj", L"Nej!" };
static const wchar_t *MX_MOURN[] = { L"Nej...", L"Wake up!", L"Oj, no...", L"Please..." };
static const wchar_t *MX_REVIVE[] = { L"Huh? Aj...", L"I'm back!", L"What happened?" };
static const wchar_t *MX_PATCH[] = { L"Tack!", L"Thank you!", L"Much better!" };

/* ============================================================ conversations
 * a starts, b answers; `who` says who speaks each line ('a' or 'b'). Any pair can also be started by b (roles swap). */
enum { WHO_CLOCKWISE, WHO_CCW, WHO_MINA, WHO_YOTTSU, WHO_BRANDON, WHO_GABRIELLE, WHO_CICI, WHO_ELIA, WHO_NONAME, WHO_TREY, WHO_CIRCUIT, WHO_PIERRE, WHO_ROCK, WHO_KAI, WHO_PLAYERZ, WHO_DEW, WHO_MAXI, WHO_COUNT };
typedef struct { int a, b; const char *who; const wchar_t *l[6]; } Convo;

static const Convo CONVOS[] = {
    { WHO_CLOCKWISE, WHO_MINA, "aba", { L"h,ey", L"hello.", L"...h,i" } },
    { WHO_CLOCKWISE, WHO_MINA, "aba", { L"d,id y,ou e,at", L"did you?", L"...n,o" } },
    { WHO_CLOCKWISE, WHO_MINA, "aba", { L"i'm t,ired", L"you're always tired.", L"c,orrect" } },
    { WHO_CLOCKWISE, WHO_MINA, "ab", { L"n,ice sl,eeves", L"thank you." } },
    { WHO_MINA, WHO_CLOCKWISE, "abab", { L"you should rest.", L"i'm r,esting n,ow", L"standing up?", L"y,es" } },
    { WHO_MINA, WHO_CLOCKWISE, "ab", { L"are you alright?", L"n,o b,ut th,anks" } },
    { WHO_MINA, WHO_CLOCKWISE, "aba", { L"stand up straight.", L"i'm a c,lock n,ot a r,uler", L"...hm." } },
    { WHO_CLOCKWISE, WHO_CCW, "aba", { L"wh,at d,o y,ou w,ant", L"nothing lol", L":/" } },
    { WHO_CLOCKWISE, WHO_CCW, "aba", { L"st,op s,aying y,ams", L"yams", L";-;" } },
    { WHO_CCW, WHO_CLOCKWISE, "ababa", { L"yo brother", L"h,i", L"did u sleep", L"n,o", L"go sleep!!" } },
    { WHO_CCW, WHO_CLOCKWISE, "abab", { L"bro u good?", L"i'm f,ine", L"u sure?", L"n,o" } },
    { WHO_CCW, WHO_CLOCKWISE, "abab", { L"race u", L"n,o", L"scared?", L"...y,es" } },
    { WHO_CLOCKWISE, WHO_YOTTSU, "aba", { L"h,ey k,id", L"DAD!!", L"...h,i" } },
    { WHO_CLOCKWISE, WHO_YOTTSU, "ab", { L"b,e c,areful", L"i will!!" } },
    { WHO_YOTTSU, WHO_CLOCKWISE, "abab", { L"dad!! dad!!", L"wh,at", L"hi!!", L"...h,i" } },
    { WHO_YOTTSU, WHO_CLOCKWISE, "aba", { L"play with me!!", L"f,ive m,inutes", L"yay!!" } },
    { WHO_YOTTSU, WHO_CLOCKWISE, "aba", { L"dad look!!", L"i'm l,ooking", L"hehe" } },
    { WHO_YOTTSU, WHO_CLOCKWISE, "abab", { L"dad are you tired?", L"y,es", L"why?", L"i'm a,lways t,ired" } },
    { WHO_MINA, WHO_YOTTSU, "ab", { L"be careful.", L"i will mom!!" } },
    { WHO_MINA, WHO_YOTTSU, "aba", { L"did you eat?", L"yes!! ...no", L"yottsu." } },
    { WHO_YOTTSU, WHO_MINA, "aba", { L"mom!! look!!", L"i'm looking.", L"hehe" } },
    { WHO_YOTTSU, WHO_MINA, "ab", { L"i love you mom!!", L"i love you too." } },
    { WHO_CCW, WHO_YOTTSU, "abab", { L"hey kiddo", L"aunt mia!!", L"yams?", L"YAMS!!" } },
    { WHO_YOTTSU, WHO_CCW, "ab", { L"aunt mia!! play!!", L"ok ok lol" } },
    { WHO_CCW, WHO_MINA, "abab", { L"hiii mina", L"hello, mia.", L"u look nice today", L"thank you." } },
    { WHO_MINA, WHO_CCW, "aba", { L"mia, have you eaten?", L"duh lol", L"good." } },
    { WHO_CCW, WHO_MINA, "ab", { L"is my brother sleeping again", L"probably." } },
    { WHO_YOTTSU, WHO_BRANDON, "abab", { L"brandon!! hi!!", L"...hey, yottsu.", L"wanna play??", L"...maybe after coffee." } },
    { WHO_BRANDON, WHO_GABRIELLE, "aba", { L"...hey.", L"hmph.", L"...okay then." } },
    { WHO_GABRIELLE, WHO_BRANDON, "abab", { L"you again.", L"...me again.", L"hmph.", L"...cool." } },
    { WHO_CICI, WHO_CLOCKWISE, "abab", { L"hiii clockwise!! :3", L"h,i c,ici", L"you're my favorite!!", L"...th,anks \x2665" } },
    { WHO_CICI, WHO_YOTTSU, "abab", { L"yottsu!! :3", L"CICI!!", L"tag??", L"TAG!!" } },
    { WHO_CICI, WHO_MINA, "aba", { L"hi mina!! :3", L"hello, cici.", L"hehe \x2665" } },
    { WHO_NONAME, WHO_CLOCKWISE, "abab", { L"clockwise...", L"...h,i n,o n,ame", L"hehe", L"w,hy are y,ou st,aring" } },
    { WHO_NONAME, WHO_CCW, "aba", { L"huh? clock?", L"wrong clock lol", L"oh" } },
    { WHO_ELIA, WHO_CLOCKWISE, "abab", { L"hello, darling~", L"...h,i e,lia", L"you look tired~", L"i,'m al,ways t,ired" } },
    { WHO_ELIA, WHO_GABRIELLE, "aba", { L"what cute ears~", L"don't touch them.", L"hehe~" } },
    { WHO_CCW, WHO_CICI, "abab", { L"cici!! yams??", L"yams!! :3", L"YAMS", L"YAAAMS" } },
    { WHO_MINA, WHO_NONAME, "aba", { L"are you lost?", L"huh? maybe", L"...i'll walk with you." } },
    { WHO_BRANDON, WHO_CICI, "abab", { L"...hey, cici.", L"hiii brandon!! :3", L"you're loud.", L"hehe \x2665" } },
    { WHO_ELIA, WHO_NONAME, "aba", { L"hello there~", L"huh? hi", L"hehe~ how cute~" } },
    { WHO_GABRIELLE, WHO_YOTTSU, "aba", { L"hey yottsu.", L"gabrielle!! hi hi!!", L"...cute." } },
    { WHO_TREY, WHO_CLOCKWISE, "abab", { L"bro you good", L"n,o", L"same lol", L"w,hy are w,e s,o t,ired" } },
    { WHO_TREY, WHO_CLOCKWISE, "aba", { L"whats the time", L"d,on't a,sk", L"rip" } },
    { WHO_TREY, WHO_CCW, "abab", { L"hey mia", L"yams", L"bro what", L"YAMS" } },
    { WHO_TREY, WHO_MINA, "aba", { L"mina you good", L"yes. are you coding again?", L"...maybe" } },
    { WHO_YOTTSU, WHO_TREY, "abab", { L"trey!! play!!", L"after this bug", L"you always say that!!", L"ok ok lets go" } },
    { WHO_TREY, WHO_YOTTSU, "aba", { L"hey kiddo", L"TREY!!", L"calm down lol" } },
    { WHO_TREY, WHO_CICI, "abab", { L"cici did you see this video", L"which one!! :3", L"nvm it has an ad every 30 seconds", L"ew" } },
    { WHO_CICI, WHO_TREY, "aba", { L"trey!! what are you doing :3", L"pushing to main", L"dont!!" } },
    { WHO_TREY, WHO_BRANDON, "abab", { L"hey brandon", L"...hey.", L"you follow me on github yet", L"...no." } },
    { WHO_GABRIELLE, WHO_TREY, "aba", { L"you're always on that screen.", L"yeah i know", L"hmph." } },
    { WHO_ELIA, WHO_TREY, "aba", { L"what are you typing, dear~", L"code", L"how studious~" } },
    { WHO_CIRCUIT, WHO_TREY, "abab", { L"trey you ever play project brutality", L"no why", L"lowkey you should", L"maybe after this bug" } },
    { WHO_TREY, WHO_CIRCUIT, "aba", { L"bro what are you modding", L"brutal doom stuff", L"of course" } },
    { WHO_CIRCUIT, WHO_CLOCKWISE, "aba", { L"wanna play chess", L"w,hat's c,hess", L"free lunch bro" } },
    { WHO_CIRCUIT, WHO_MINA, "abab", { L"mina you play chess right", L"yes.", L"you left your queen undefended", L"...i did not." } },
    { WHO_CCW, WHO_CIRCUIT, "abab", { L"circuit yams!!", L"yams??", L"YAMS", L"bro what" } },
    { WHO_YOTTSU, WHO_CIRCUIT, "aba", { L"circuit what's on your face??", L"a visor", L"cool!!" } },
    { WHO_CIRCUIT, WHO_BRANDON, "abab", { L"brandon you mod anything", L"...no.", L"lowkey you should", L"...no." } },
    { WHO_CICI, WHO_CIRCUIT, "aba", { L"circuit!! is your arm ok :3", L"yeah its fine", L"ouch!!" } },
    { WHO_CIRCUIT, WHO_ELIA, "aba", { L"elia you good", L"how sweet of you to ask~", L"lol" } },
    { WHO_PIERRE, WHO_CIRCUIT, "abab", { L"im going to emulate some games", L"bro which ones", L"all of them...", L"lowkey respect" } },
    { WHO_PIERRE, WHO_TREY, "aba", { L"im hungry for some sandwich...", L"same lol", L"i know what we're going to do today!" } },
    { WHO_TREY, WHO_PIERRE, "abab", { L"pierre you good", L"bonjour...", L"bro", L"im bored..." } },
    { WHO_PIERRE, WHO_CLOCKWISE, "aba", { L"bonjour", L"h,ola", L"...sandwich?" } },
    { WHO_PIERRE, WHO_MINA, "abab", { L"mina... bonjour", L"hello.", L"im hungry for some sandwich...", L"i'll make you one." } },
    { WHO_CCW, WHO_PIERRE, "aba", { L"pierre yams!!", L"yams...?", L"YAMS" } },
    { WHO_YOTTSU, WHO_PIERRE, "abab", { L"pierre you're so fluffy!!", L"thank you...", L"can i pet you??", L"of course... gently" } },
    { WHO_PIERRE, WHO_CICI, "aba", { L"cici... i know what we're going to do today!", L"what!! :3", L"sandwiches..." } },
    { WHO_ROCK, WHO_TREY, "abab", { L"Trey! Want to try RockOS?", L"bro no", L"It's really good!", L"it's really not lol" } },
    { WHO_TREY, WHO_ROCK, "aba", { L"rock how's the os going", L"RockOS Slate 1.10 will be out soon!", L"rip" } },
    { WHO_ROCK, WHO_CIRCUIT, "abab", { L"Circuit, RockOS has a chess app!", L"does it work", L"...It will soon!", L"lowkey no" } },
    { WHO_PIERRE, WHO_ROCK, "aba", { L"rock... bonjour", L"Hi! Have you heard of RockOS?", L"i know what we're going to do today..." } },
    { WHO_ROCK, WHO_CLOCKWISE, "aba", { L"Clockwise, RockOS can tell time too!", L"w,e a,lready h,ave t,hat", L"Oh! Right!" } },
    { WHO_ROCK, WHO_MINA, "abab", { L"Mina, would you use RockOS?", L"no.", L"Not even a little?", L"...no." } },
    { WHO_CCW, WHO_ROCK, "aba", { L"rock yams!!", L"Yams? Is that a RockOS thing?", L"YAMS" } },
    { WHO_YOTTSU, WHO_ROCK, "abab", { L"rock rock!! what's rockos!!", L"It's the best OS ever!", L"can i play games on it??", L"...Not yet!" } },
    { WHO_ROCK, WHO_BRANDON, "abab", { L"Brandon, RockOS is better then Plaayerz's OS!", L"...who?", L"Exactly!", L"...okay." } },
    { WHO_KAI, WHO_TREY, "abab", { L"Trey, 日本語、勉強しない？", L"bro what", L"中文也可以！", L"i only know english lol" } },
    { WHO_TREY, WHO_KAI, "aba", { L"kai did you see the drama on x", L"I'm neutral about it, honestly.", L"smart" } },
    { WHO_KAI, WHO_ROCK, "abab", { L"Rock, how is RockOS?", L"The best OS ever!", L"Well, I got Spawnsaken once.", L"Is that an OS?!" } },
    { WHO_KAI, WHO_CIRCUIT, "aba", { L"Circuit, 你好！", L"uh... hi?", L"Close enough." } },
    { WHO_PIERRE, WHO_KAI, "abab", { L"kai... bonjour", L"Bonjour! こんにちは！", L"bonjour... konnichiwa...", L"你好!" } },
    { WHO_KAI, WHO_MINA, "aba", { L"Mina, ありがとう for the tea.", L"...you're welcome.", L"谢谢！" } },
    { WHO_YOTTSU, WHO_KAI, "abab", { L"kai kai!! say something in japanese!!", L"こんにちは！", L"WOW!! now chinese!!", L"你好！" } },
    { WHO_KAI, WHO_CICI, "aba", { L"Cici, 可愛い！", L"hehe what does that mean :3", L"Cute!" } },
    { WHO_PLAYERZ, WHO_ROCK, "abab", { L"Rock I asked the AI about RockOS", L"What did it say?", L"It got quiet", L"It's just thinking!" } },
    { WHO_ROCK, WHO_PLAYERZ, "aba", { L"Playerz, RockOS is better then DEXOS!", L"It's not", L"Plaayerz's OS isn't that good!" } },
    { WHO_PLAYERZ, WHO_TREY, "abab", { L"Trey the AI knows niche fandoms", L"bro what", L"It knows warrior cats", L"lol ok" } },
    { WHO_PLAYERZ, WHO_CIRCUIT, "aba", { L"Circuit it got it correct", L"got what correct", L"See" } },
    { WHO_KAI, WHO_PLAYERZ, "abab", { L"Playerz, AIってすごいですね", L"It knows niche fandoms", L"中文也知道吗？", L"Probably" } },
    { WHO_DEW, WHO_PLAYERZ, "abab", { L"what the hell are you doing dumbass", L"Nothing", L"please go away", L"Who's that" } },
    { WHO_PLAYERZ, WHO_DEW, "aba", { L"Dew why are you a rook", L"they call me dew, the best auraful trust me.", L"Singus made it" } },
    { WHO_DEW, WHO_ROCK, "abab", { L"please go away", L"But i haven't told you about RockOS yet!", L"that's why", L"Rude!" } },
    { WHO_DEW, WHO_TREY, "aba", { L"trey what the hell are you doing", L"pushing to main", L"dumbass" } },
    { WHO_CICI, WHO_DEW, "abab", { L"dew!! you look so cool :3", L"go away", L"aww you're blushing", L"i'm not" } },
    { WHO_DEW, WHO_KAI, "aba", { L"kai please go away", L"はい、すぐに！", L"i didn't mean it like that" } },
    { WHO_YOTTSU, WHO_DEW, "aba", { L"dew!! dew!! play with me!!", L"please go away", L"no!!" } },
    { WHO_MAXI, WHO_CIRCUIT, "abab", { L"Circuit, schack?", L"you left your queen undefended", L"Aj!- I did?", L"free lunch bro" } },
    { WHO_MAXI, WHO_KAI, "abab", { L"Kai, have you heard of 音MADs?", L"もちろん！", L"Hallå! Ärligt talat, I love them", L"我也是！" } },
    { WHO_TREY, WHO_MAXI, "aba", { L"maxi what station is this", L"Slussen... or T-centralen...", L"bro" } },
    { WHO_MAXI, WHO_PLAYERZ, "aba", { L"Playerz, geez, what time is it?", L"Who's that", L"Never mind" } },
    { WHO_DEW, WHO_MAXI, "abab", { L"please go away", L"Hallå to you too", L"what the hell does that mean", L"It means hello!" } },
    { WHO_MAXI, WHO_ROCK, "aba", { L"Rock, does RockOS have a train map?", L"Not yet, but soon!", L"Slussen, T-centralen..." } },
    { WHO_YOTTSU, WHO_MAXI, "abab", { L"maxi maxi!! what's that word!!", L"Hallå! It means hello", L"hallå!!", L"Perfect!" } },
    { WHO_PIERRE, WHO_MAXI, "aba", { L"maxi... bonjour", L"Hallå! Tjena!", L"mm... sandwich?" } },
    { WHO_TREY, WHO_NONAME, "abab", { L"who are you", L"huh? idk", L"same lol", L"cool" } },
};
#define CONVO_COUNT (int)(sizeof(CONVOS) / sizeof(CONVOS[0]))

/* what someone shouts when you throw a family member: REACT[watcher][thrown];
   what they cry out when someone goes down: DOWN[watcher][victim] */
static const wchar_t *REACT[WHO_COUNT][WHO_COUNT] = {
    /* clockwise  */ { L"", L"HAHA", L"p,ut h,er d,own!!", L"th,at's m,y s,on!!", L"h,ey!!", L"w,hoa", L"\x00a1" L"c,uidado!", L"h,uh", L"w,here's h,e g,oing" , L"bro lol", L"bro lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* ccw        */ { L"BROTHER lol", L"", L"mina!!", L"kiddo!!", L"brandon!! lol", L"gabby!!", L"fly cici fly!!", L"lmao elia", L"no name?? lol" , L"mia flew lol", L"mia??", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* mina       */ { L"...he'll be fine.", L"mia...", L"", L"be careful with him!", L"oh dear.", L"gently, please.", L"careful!", L"hm.", L"...oh." , L"mina??", L"oh no", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* yottsu     */ { L"DAD!!", L"aunt mia's flying!!", L"MOM!!", L"", L"BRANDON!!", L"WOW!!", L"cici!!", L"whoa!!", L"he's flying!!" , L"kiddo lol", L"kiddo!!", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* brandon    */ { L"...dude.", L"whoa.", L"hey, careful.", L"YOTTSU-", L"", L"gabrielle!", L"yikes.", L"...huh.", L"uh." , L"bro.", L"bro...", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* gabrielle  */ { L"hmph. deserved.", L"whoa!", L"hey!!", L"careful!!", L"HA.", L"", L"cici!!", L"serves her right.", L"...what." , L"yikes", L"yikes", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* cici       */ { L"wheee!! :3", L"mia flying!!", L"mina!!", L"yottsu!!", L"brandon!!", L"gabby!!", L"", L"elia!!", L"no name!! :3" , L"cici??", L"cici!!", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* elia       */ { L"hehe~", L"oh my~", L"how rough~", L"little one~!", L"hehe~", L"oh dear~", L"cute~", L"", L"hehe~ he didn't notice~" , L"lmao", L"elia lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* noname     */ { L"clockwise!!", L"huh?", L"oh?", L"wheee?", L"huh", L"whoa", L"fox!!", L"huh?", L"" , L"huh", L"no name lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* trey       */ { L"bro lol", L"mia??", L"oh no", L"kiddo!!", L"bro...", L"yikes", L"cici!!", L"elia lol", L"no name lol", L"", L"bro lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* circuit    */ { L"bro lol", L"mia??", L"oh no", L"kiddo!!", L"bro...", L"yikes", L"cici!!", L"elia lol", L"no name lol", L"trey lol", L"", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* pierre     */ { L"oh my...", L"mia...", L"oh no", L"kiddo...", L"oh...", L"oh dear...", L"cici...", L"elia...", L"hm...", L"trey...", L"circuit...", L"", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* rock       */ { L"Whoa!", L"Mia!", L"Oh no!", L"Kiddo!", L"Whoa!", L"Oh!", L"Cici!", L"Elia!", L"Huh?", L"Trey!", L"Circuit!", L"Pierre!", L"", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* kai        */ { L"あっ！", L"Mia！", L"Oh no!", L"Kiddo!", L"あっ!", L"Oh!", L"Cici!", L"Elia!", L"Huh?", L"Trey!", L"Circuit!", L"Pierre!", L"Rock!", L"", L"Hm, Who's that", L"what the hell", L"Oj!" },
    /* playerz    */ { L"Whoa", L"Mia", L"Oh no", L"Kid", L"Whoa", L"Oh", L"Cici", L"Elia", L"Huh", L"Trey", L"Circuit", L"Pierre", L"Rock", L"Kai", L"", L"Dew", L"Oj!" },
    /* dew        */ { L"dumbass", L"mia?", L"oh no", L"kid!", L"hey", L"ow", L"cici", L"elia", L"huh", L"trey", L"circuit", L"pierre", L"rock lol", L"kai", L"playerz", L"", L"Oj!" },
    /* maxi       */ { L"Oj!", L"Mia!", L"Oj, no!", L"Kid!", L"Oj!", L"Oj!", L"Cici!", L"Elia!", L"Hm?", L"Trey!", L"Circuit!", L"Pierre!", L"Rock!", L"Kai!", L"Playerz!", L"Dew!", L"" },
};
static const wchar_t *DOWN[WHO_COUNT][WHO_COUNT] = {
    /* clockwise  */ { L"", L"h,ermana!!", L"MINA!!", L"YOTTSU!! n,o n,o n,o", L"h,ey, k,id!!", L"n,o n,o", L"\x00bf" L"c,ici?!", L"...e,lia?", L"h,ey,, w,ake up,," , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* ccw        */ { L"BROTHER!!", L"", L"MINA!!", L"KIDDO!!", L"brandon!!", L"GABBY!!", L"CICI!!", L"elia!!", L"no name!!" , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* mina       */ { L"...no. no no no.", L"mia!", L"", L"YOTTSU!", L"brandon!", L"gabrielle!", L"cici!", L"elia...", L"...!" , L"trey!", L"circuit!", L"pierre!", L"rock!", L"kai!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* yottsu     */ { L"DAD!! ;-;", L"AUNT MIA!!", L"MOM!! ;-;", L"", L"BRANDON!! ;-;", L"GABRIELLE!!", L"CICI!!", L"elia??", L"no name!!" , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* brandon    */ { L"...hey!", L"mia!!", L"mina!", L"YOTTSU!!", L"", L"GABRIELLE!!", L"cici!", L"...elia?", L"hey..." , L"trey!", L"circuit!", L"pierre!", L"rock!", L"kai!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* gabrielle  */ { L"clockwise!", L"mia!!", L"mina!!", L"yottsu!!", L"...brandon?!", L"", L"CICI!!", L"elia?!", L"no name!" , L"trey?!", L"circuit?!", L"pierre?!", L"rock?!", L"kai?!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* cici       */ { L"CLOCKWISE!! ;-;", L"MIA!!", L"MINA!!", L"YOTTSU!!", L"BRANDON!!", L"GABBY!!", L"", L"ELIA!!", L"NO NAME!! ;-;" , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* elia       */ { L"...oh~", L"oh my...", L"mina...", L"little one...", L"...oh.", L"oh dear...", L"cici...", L"", L"...hm." , L"trey...", L"circuit...", L"pierre...", L"rock...", L"kai...", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* noname     */ { L"CLOCKWISE?!", L"huh?", L"oh no", L"wake up?", L"huh", L"oh", L"fox?", L"huh?", L"" , L"trey?", L"circuit?", L"pierre?", L"rock?", L"kai?", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* trey       */ { L"BRO!!", L"MIA!!", L"mina bro", L"YOTTSU!!", L"hey brandon", L"gabrielle!!", L"CICI!!", L"elia bro", L"no name bro", L"", L"CIRCUIT BRO", L"PIERRE BRO", L"ROCK BRO", L"KAI BRO", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* circuit    */ { L"BRO!!", L"MIA!!", L"mina bro", L"YOTTSU!!", L"hey brandon", L"gabrielle!!", L"CICI!!", L"elia bro", L"no name bro", L"TREY BRO", L"", L"PIERRE BRO", L"ROCK BRO", L"KAI BRO", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* pierre     */ { L"oh no...", L"mia...!", L"mina...", L"yottsu...!", L"brandon...", L"gabrielle...", L"cici...!", L"elia...", L"no name...", L"trey...!", L"circuit...!", L"", L"rock...!", L"kai...!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* rock       */ { L"Oh no!", L"Mia!!", L"Mina!", L"Yottsu!!", L"Brandon!", L"Gabrielle!", L"Cici!", L"Elia!", L"No Name!", L"Trey!!", L"Circuit!!", L"Pierre!", L"", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* kai        */ { L"Oh no!", L"Mia!!", L"Mina!", L"Yottsu!!", L"Brandon!", L"Gabrielle!", L"Cici!", L"Elia!", L"No Name!", L"Trey!!", L"Circuit!!", L"Pierre!", L"Rock!!", L"", L"PLAYERZ!!", L"DEW!!", L"MAXI!!" },
    /* playerz    */ { L"Oh no", L"Mia", L"Mina", L"Yottsu", L"Brandon", L"Gabrielle", L"Cici", L"Elia", L"No Name", L"Trey", L"Circuit", L"Pierre", L"Rock!!", L"Kai", L"", L"Dew", L"MAXI!!" },
    /* dew        */ { L"what the hell", L"mia!", L"mina!", L"yottsu!", L"brandon", L"gabrielle", L"cici", L"elia", L"no name", L"trey!!", L"circuit!", L"pierre", L"rock", L"kai!", L"playerz!!", L"", L"MAXI!!" },
    /* maxi       */ { L"Aj, no!", L"Mia!!", L"Mina!", L"Yottsu!!", L"Brandon!", L"Gabrielle!", L"Cici!", L"Elia!", L"No Name!", L"Trey!!", L"Circuit!!", L"Pierre!", L"Rock!!", L"Kai!!", L"Playerz!", L"Dew!!", L"" },
};
