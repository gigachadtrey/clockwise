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
    L"i c,ould f,all asl,eep r,ight h,ere", L"w,hat are y,ou w,orking on", L"o,ne m,ore m,inute th,en n,ap",
    L"is a,nyone t,here", L"my g,ears a,re s,tiff", L"i w,as b,uilt to t,ick n,ot t,his", L"s,omeone w,ind me up", L"w,hat d,ay is it e,ven", L"y,our w,ifi l,ooks t,ired", L"i m,iss my d,esk", L"do c,locks d,ream", L"i c,ounted to a t,housand. t,wice", L"my f,eet a,re n,umb", L"t,his w,indow is c,old", L"y,'all a,re l,oud", L"i n,eed c,offee a,nd i am a c,lock", L"w,ho m,oved t,he f,loor", L"is it l,unch y,et", L"i,'m t,hinking. d,on't w,atch", L"t,he c,ursor k,eeps f,ollowing me", L"o,ne m,ore t,ick t,hen i q,uit", L"i s,aw n,othing", L"my b,attery is e,motional", L"y,ou s,hould b,link m,ore", L"i,'ve b,een s,tanding h,ere f,orever", L"w,hy a,re t,here so m,any t,abs", L"q,ue a,burrido", L"q,uiero d,ormir", L"n,ot my p,roblem", L"t,ime f,lies. i d,on't", L"i c,ould u,se a c,hair", L"h,ello f,rom t,he b,ottom of t,he s,creen", L"i,'m r,unning f,ive m,inutes l,ate on p,urpose", L"s,omebody s,ay s,omething", L"f,ine. i,'ll t,alk to m,yself", L"g,ood t,alk", L"do y,ou e,ver c,lose t,hings",
    L"i h,ad a d,ream i w,as d,igital", L"s,omeone o,wes me a n,ap", L"is it s,till t,oday", L"i t,ick t,herefore i am", L"t,hat w,indow is j,udging me", L"my s,econd h,and is on s,trike", L"i s,hould g,et a h,obby", L"h,obbies t,ake t,ime. i am t,ime", L"qu,e calor", L"y,a no puedo", L"do y,ou h,ear t,hat. i,t's me", L"i,'d l,ike a r,efund on s,tanding", L"is a,nybody c,ounting b,esides me", L"i f,orgot w,hat i f,orgot", L"t,he t,askbar is my p,orch", L"we n,eed b,etter f,loors", L"i,'m o,ne t,ick f,rom c,rying" };
static const wchar_t *CW_CLICK[] = { L"h,ey!!", L"d,on't p,oke m,e", L"\x00bf\x00a1q,u\x00e9!?", L"ow,,", L"w,hat d,o y,ou w,ant ;-;",
    L"st,op it,,", L"wh,at", L"q,uit it", L"wh,at n,ow", L"i'm aw,ake i'm aw,ake", L"p,oke m,e ag,ain i d,are y,ou", L"o,uch?",
    L"y,es h,ello", L"c,an i h,elp y,ou ;-;",
    L"ay", L"t,hat's my f,ace", L"w,atch t,he g,lass", L"i f,elt t,hat", L"no t,ouching", L"w,hat d,id i do", L"a,re y,ou b,ored t,oo", L"q,ue q,uieres", L"e,asy e,asy", L"y,ou a,gain", L"h,ands o,ff",
    L"r,eally", L"n,ot t,he n,ose", L"ay ya" };
static const wchar_t *CW_DRAG[] = { L"p,ut m,e d,own", L"AAAA,,A", L"n,o n,o n,o", L"b,\x00e1j,ame!!", L"w,here are we g,oing",
    L"n,ot ag,ain", L"i'm g,onna b,e s,ick", L"w,hy d,o y,ou d,o th,is", L"o,kay th,is is f,ine", L"s,u\x00e9lt,ame!!",
    L"oh no n,ot t,his", L"i,'m d,izzy", L"s,et me d,own g,ently", L"b,ajame", L"my g,ears", L"w,here n,ow", L"i d,idn't a,gree to t,his", L"t,oo h,igh", L"y,ou o,we me",
    L"p,ut. me. d,own", L"t,his is a l,ot of up" };
static const wchar_t *CW_THROWN[] = { L"AAAAA,,A", L"WH,Y", L"n,ooo,,", L"i'm fl,ying ;-;", L"a,dios,,", L"n,OT AG,AIN",
    L"A,YUDA", L"N,OT T,HE F,ACE", L"i r,egret e,verything", L"w,eee. no. n,ot w,ee", L"t,ick t,ock S,PLAT" };
static const wchar_t *CW_LAND[] = { L"ow,,", L"r,ude,,", L"m,y h,ead,,", L"w,hy,,", L"o,w o,w o,w", L"m,y sp,ine", L"i h,ate th,is",
    L"c,ool. gr,eat.",
    L"c,runch", L"my g,lass", L"t,hat w,as r,ude", L"i,'m c,racked n,ow", L"ay mi e,spalda", L"z,ero s,tars", L"i,'ll w,alk n,ext t,ime",
    L"ay el p,iso", L"t,hat r,eset me" };
static const wchar_t *CW_GETUP[] = { L"i'm o,kay,,", L"...wh,o d,id th,at", L"i'll r,emember th,is", L"m,y c,lock f,ace is f,ine r,ight?",
    L"ow,,", L"n,ever ag,ain",
    L"s,till t,icking", L"i,'m f,ine. i,'m n,ot", L"w,ho k,eeps d,oing t,his", L"my p,ride h,urts", L"b,ack up. s,adly" };
static const wchar_t *CW_WAKE[] = { L"\x00bfq,u\x00e9?! i w,as s,leeping", L"h,uh?? wh,o", L"f,ive m,ore m,inutes,,", L"i w,asn't sl,eeping",
    L"i w,as d,reaming", L"no f,ive m,ore", L"is it m,orning", L"d,on't" };
static const wchar_t *CW_PET[] = { L"...th,anks", L"mm,,", L"o,kay th,at's n,ice", L"d,on't t,ell a,nyone", L"\x2665",
    L"o,k f,ine k,eep g,oing", L"i'm n,ot a c,at", L"th,is is n,ice ;-;", L"...m,ore",
    L"t,hat's n,ice", L"ok y,ou c,an s,tay", L"d,on't s,top y,et", L"i l,ike y,ou a l,ittle", L"g,racias", L"y,ou're w,arm",
    L"ok i f,orgive y,ou", L"k,eep t,hat up" };
static const wchar_t *CW_WAVE[] = { L"h,,i", L"h,,i h,i", L"y,o", L"h,ey",
    L"hi", L"oh. h,ey", L"q,ue o,nda" };
static const wchar_t *CW_HI[] = { L"ar,io", L"ar,io. i'm h,ere", L"h,,i. ar,io",
    L"i,'m b,ack", L"y,ou c,alled" };
static const wchar_t *CW_BYE[] = { L"ari,O", L"ari,O. b,ye", L"f,inally. ari,O",
    L"f,inally a n,ap", L"b,ye b,ye" };
static const wchar_t *CW_ZZZ[] = { L"z,,z,,Z", L"zz,,z",
    L"t,ick... z,zz", L"mm f,ive m,inutes" };
static const wchar_t *CW_WINDOW[] = { L"n,ice v,iew", L"i'm o,n y,our w,indow n,ow", L"d,on't cl,ose th,is", L"h,igh gr,ound",
    L"n,ice r,oof", L"i c,an s,ee e,verything", L"d,on't m,inimize me", L"is t,his w,indow i,mportant" };
static const wchar_t *CW_RIDE[] = { L"WH,OA", L"sl,ow d,own!!", L"wh,ere are w,e g,oing", L"i'm r,iding it ;-;",
    L"s,top s,haking it", L"i,'m w,indsick", L"h,old it s,till" };
static const wchar_t *CW_STARE[] = { L"wh,at are y,ou l,ooking at", L"...h,i?", L"y,ou're st,aring", L"i c,an s,ee y,our c,ursor",
    L"c,an i h,elp y,ou", L"t,hat's a l,ot of l,ooking", L"b,link a,lready" };
static const wchar_t *CW_HOP[] = { L"b,oing,,", L"wh,y am i j,umping", L"h,op.",
    L"up we go", L"w,hy d,id i do t,hat", L"h,up" };
static const wchar_t *CW_MORNING[] = { L"g,ood m,orning,, i g,uess", L"t,oo e,arly", L"m,orning ;-;",
    L"b,uenos d,ias i g,uess", L"t,he s,un is t,oo l,oud", L"c,offee f,irst" };
static const wchar_t *CW_NIGHT[] = { L"it's l,ate. g,o to sl,eep", L"y,ou're st,ill u,p?", L"i'm t,ired a,nd it's n,ight",
    L"i,t's b,edtime", L"t,urn t,he s,creen d,own", L"we s,hould s,leep" };
static const wchar_t *CW_COMFORT[] = { L"y,ou o,kay?", L"h,ey. y,ou al,ive?", L"th,at l,ooked b,ad",
    L"b,reathe. y,ou're ok", L"t,hat f,all w,as b,ad", L"w,ant a h,and" };
static const wchar_t *CW_TAG[] = { L"t,ag. y,ou're it", L"t,ag,,",
    L"y,ou're it n,ow", L"c,atch me s,lowly" };
static const wchar_t *CW_CATCH[] = { L"g,ot y,ou", L"c,aught y,ou ;-;",
    L"t,ag. ha", L"t,oo s,low" };
static const wchar_t *CW_TAGEND[] = { L"i'm t,ired n,ow", L"o,kay i'm d,one",
    L"my l,egs q,uit", L"g,ood g,ame i g,uess" };
static const wchar_t *CW_KNOCK[] = { L"OW,, w,hat w,as th,at", L"\x00bfQ,U\x00c9?!", L"wh,o th,rew th,at",
    L"w,atch it", L"w,ho d,id t,hat", L"r,ude" };
static const wchar_t *CW_HUG[] = { L"...h,ug?", L"c,ome h,ere i g,uess",
    L"ok o,ne h,ug", L"c,ome h,ere" };
static const wchar_t *CW_HUGBACK[] = { L"...o,kay", L"o,kay o,kay", L"...\x2665",
    L"w,arm", L"t,hanks", L"ok t,hat h,elped" };
static const wchar_t *CW_SHOT[] = { L"AY,,", L"OW,, \x00bfqu\x00e9?!", L"y,ou sh,ot m,e??", L"th,at h,urt ;-;", L"i'm l,eaking,,",
    L"st,op sh,ooting m,e", L"\x00bfp,or qu\x00e9?!", L"n,ot c,ool", L"m,y c,lock,,", L"r,ude",
    L"n,ot t,he g,ears", L"ay q,ue d,olor", L"w,hy w,ould y,ou", L"i,'m t,icking w,eird", L"s,top it", L"t,hat's n,ot f,unny" };
static const wchar_t *CW_SCARED[] = { L"\x00a1g,un!!", L"is th,at a g,un??", L"o,kay n,ope", L"w,hy d,o y,ou h,ave th,at",
    L"p,ut th,at d,own,,", L"d,on't sh,oot,,", L"r,un r,un r,un",
    L"p,ut it a,way", L"n,ot me", L"i,'m j,ust a c,lock", L"no no no" };
static const wchar_t *CW_MOURN[] = { L"...", L"n,o,,", L"h,ey,, w,ake up,,", L"w,hy w,ould y,ou d,o th,at", L"th,is isn't f,unny",
    L"p,lease g,et up", L"t,his is b,ad", L"i,'ll w,ait w,ith y,ou", L"c,ome b,ack" };
static const wchar_t *CW_REVIVE[] = { L"...i'm al,ive?", L"wh,at h,appened", L"m,y h,ead,,", L"d,id i d,ie", L"n,ever d,o th,at ag,ain",
    L"w,hat y,ear is it", L"i,'m t,icking a,gain", L"t,hat w,as d,ark" };
static const wchar_t *CW_PATCH[] = { L"th,anks,,", L"b,etter", L"st,ill h,urts,,", L"o,kay. f,ixed.",
    L"m,uch b,etter", L"y,ou f,ixed me", L"g,racias" };

/* ============================================================ Counterclockwise */
static const wchar_t *CC_IDLE[] = { L"heyyy", L"yams!!", L"where's my brother lol", L"im so bored", L"ooo shiny screen", L"hiii :D",
    L"yams yams yams", L"lets gooo", L"whatcha doin", L"this is so yams", L"bored bored bored", L"wanna hang out?", L"im so hungry rn",
    L"snack time?", L"ur screen is cute", L"where's everyone lol", L"hehe", L"vibing", L"this desktop slaps", L"yams fr", L"omg hi",
    L"should i nap", L"ur doing great btw", L"lol", L"i could eat a whole cake", L"ok but like... yams", L"drink water!!",
    L"bro is so sleepy lol", L"i love it here",
    L"yams o'clock", L"i wanna do something", L"this wallpaper is cute", L"brooo im bored", L"who wants to dance", L"i'm speedrunning being bored", L"where did mina go", L"guess what. yams", L"i love this corner", L"ur fan is loud lol", L"i did a little spin", L"play some music pls", L"omg a new window", L"i'm so silly rn", L"are we doing anything", L"i wanna hat", L"mashed yams or baked yams", L"hiiii again", L"u look busy. anyway", L"i found a pixel", L"it's snack o'clock", L"my brother is so grumpy", L"bet i can jump higher", L"i'm the fun one", L"what if i just yell", L"yaaaams", L"ok i'm calm now", L"i lied i'm not calm", L"touch grass later tho", L"u got this", L"we should have a party", L"lowkey sleepy", L"highkey hungry", L"la la la",
    L"i'm on a yam diet. only yams", L"ur cursor is so fast", L"i named a pixel. her name is pam", L"do a backflip. no u", L"i'm soooo normal", L"wanna start a band", L"i call the top window", L"be right back. jk i live here", L"snack break part two" };
static const wchar_t *CC_CLICK[] = { L"hey!!", L"lol what", L"boop", L"yams?", L"hehe stop", L"u poked me!!", L"haha hey", L"boop boop",
    L"rude lol", L"hiii",
    L"boop back", L"what's up!!", L"that tickles", L"yes bestie", L"u rang", L"heyyy", L"ow lol",
    L"hi again lol", L"dude same" };
static const wchar_t *CC_DRAG[] = { L"wheee!!", L"put me down lol", L"WAIT WAIT", L"yams!!!", L"where r we going??", L"weeee",
    L"this is so fun lol", L"dont drop me!!",
    L"wheee higher", L"where we going bestie", L"ok but careful", L"i'm a bird now", L"my yams" };
static const wchar_t *CC_THROWN[] = { L"WHEEEE", L"yaaams!!", L"AAAA lol", L"im flyinggg",
    L"YAAAAMS", L"wooooo", L"AGAIN AGAIN", L"i believe i can fly" };
static const wchar_t *CC_LAND[] = { L"oof lol", L"im ok!!", L"again!!", L"10/10 landing", L"lmao ow", L"do it again!!",
    L"ow lol", L"10 out of 10", L"my butt", L"that was fun tho", L"oof",
    L"nailed it", L"floor hug" };
static const wchar_t *CC_GETUP[] = { L"im good!!", L"that was fun", L"again again", L"lol", L"no damage lol",
    L"i'm good!!", L"walk it off", L"that was so yams", L"again?" };
static const wchar_t *CC_WAKE[] = { L"huh?? im up im up", L"five more mins", L"huh?? oh hi", L"was napping lol",
    L"huh yams?", L"i'm up i'm up", L"was i snoring", L"hi" };
static const wchar_t *CC_PET[] = { L"hehe \x2665", L"aww ty!!", L"yams \x2665", L"more pls", L"hehe thank u", L"ur sweet", L"\x2665\x2665",
    L"hehehe yes", L"ur so nice", L"best day",
    L"yesss", L"ok ilysm" };
static const wchar_t *CC_WAVE[] = { L"hiii!!", L"heyyy", L"yoooo",
    L"hiii", L"yo yo", L"heyo" };
static const wchar_t *CC_HI[] = { L"hiii!!", L"im here!!", L"yams! hi!!",
    L"i'm here!!", L"miss me?" };
static const wchar_t *CC_BYE[] = { L"byeee \x2665", L"see ya!!", L"bye bye lol",
    L"byeee", L"later gator" };
static const wchar_t *CC_ZZZ[] = { L"zzz", L"zzz... yams...",
    L"zz yams zz", L"mmm... yams" };
static const wchar_t *CC_WINDOW[] = { L"ooo high up", L"im on ur window lol", L"nice spot",
    L"i'm so tall", L"top of the world", L"cute window", L"don't close it pls" };
static const wchar_t *CC_RIDE[] = { L"WHEE", L"this is a ride!!", L"faster lol",
    L"wheeee", L"faster!!", L"my tummy" };
static const wchar_t *CC_STARE[] = { L"hi?? lol", L"whatcha lookin at", L"ur cursor is cute",
    L"hiii?", L"u ok there", L"take a pic lol" };
static const wchar_t *CC_HOP[] = { L"boing!!", L"hop hop", L"yams!",
    L"yeet", L"watch this" };
static const wchar_t *CC_MORNING[] = { L"good morning!!", L"mornin sunshine",
    L"goooood morning", L"breakfast yams?", L"rise and shine" };
static const wchar_t *CC_NIGHT[] = { L"go to bed lol", L"it's late silly",
    L"sleepover time", L"it's late lol", L"nighty night soon" };
static const wchar_t *CC_COMFORT[] = { L"u ok??", L"omg are u alive lol", L"that looked like it hurt",
    L"u ok bestie??", L"aww that hurt huh", L"i got u" };
static const wchar_t *CC_TAG[] = { L"tag!! ur it lol", L"tag tag!!",
    L"ur it!!", L"bet u can't get me" };
static const wchar_t *CC_CATCH[] = { L"gotcha lol", L"got u!!",
    L"gotcha!!", L"yoink" };
static const wchar_t *CC_TAGEND[] = { L"ok im done lol", L"im out of breath",
    L"ok timeout", L"that was so fun" };
static const wchar_t *CC_KNOCK[] = { L"hey!! lol", L"OOF", L"bowling?? lol",
    L"hey watch it lol", L"oopsie", L"ow ow" };
static const wchar_t *CC_HUG[] = { L"hug!!", L"come here!!", L"group hug!!",
    L"c'mere" };
static const wchar_t *CC_HUGBACK[] = { L"hehe \x2665", L"yams \x2665", L"aww",
    L"awww", L"best hug", L"squeeze" };
static const wchar_t *CC_SHOT[] = { L"OW!! hey!!", L"bro u shot me??", L"ow ow ow", L"not yams!!", L"that's NOT funny",
    L"im leaking lol", L"OUCH", L"why meee",
    L"ow!! hey", L"not cool", L"my yams", L"stop it pls", L"owie", L"why me" };
static const wchar_t *CC_SCARED[] = { L"is that a GUN", L"bro put that down", L"nope nope nope", L"RUN", L"ummm??", L"not yams!!",
    L"nuh uh", L"put that down", L"i'm too cute for this", L"nope nope" };
static const wchar_t *CC_MOURN[] = { L"no no no", L"hey get up!!", L"this isn't funny", L"...", L"wake up!!",
    L"no no get up", L"this isn't fun", L"please wake up", L"i'll save u a yam" };
static const wchar_t *CC_REVIVE[] = { L"im back!! lol", L"what happened", L"did i die lol", L"yams?", L"never again",
    L"i'm back baby", L"whoa trippy", L"did i miss snacks" };
static const wchar_t *CC_PATCH[] = { L"thx!!", L"good as new", L"yams \x2665", L"all better",
    L"thanks bestie", L"all better!", L"u rock" };

/* ============================================================ Mina */
static const wchar_t *MI_IDLE[] = { L"...", L"hello.", L"it's quiet here.", L"have you eaten?", L"where did he wander off to...",
    L"take a break, okay?", L"hm.", L"a peaceful day.", L"i should tidy up.", L"where is everyone.", L"you work hard.",
    L"remember to drink water.", L"hm. quiet.", L"my sleeves are getting dusty.", L"is he napping again.", L"i'll wait here.",
    L"don't stay up too late.", L"patience.", L"what a strange place.", L"stretch your back.",
    L"the light is nice today.", L"i could make tea.", L"you've been sitting a long time.", L"it's a little cold.", L"i wonder how he is.", L"the children are loud today.", L"fold your shoulders back.", L"i don't mind waiting.", L"one thing at a time.", L"that's a lot of windows.", L"you should eat something warm.", L"i'm thinking of soup.", L"be gentle with yourself.", L"it will be fine.", L"someone should dust here.", L"i like this spot.", L"your eyes look tired.", L"breathe slowly.", L"there's no hurry.", L"he forgot his coat again.",
    L"the afternoon is slow.", L"i could mend something.", L"he'd forget his head.", L"sit up properly.", L"a warm bath would be nice.", L"the little one needs a nap.", L"i hear rain. or a fan.", L"i'll keep watch.", L"it's alright to rest.", L"eat before you work.", L"so many icons.", L"i tidied a little." };
static const wchar_t *MI_CLICK[] = { L"yes?", L"hm?", L"please don't.", L"...what is it?", L"i'm here.", L"do you need something?",
    L"...yes, hello.", L"that tickles. a little.",
    L"gently, please.", L"you called?", L"yes, dear?", L"i felt that.", L"what's wrong?", L"patience.",
    L"i'm listening.", L"hm, dear?" };
static const wchar_t *MI_DRAG[] = { L"put me down, please.", L"...really?", L"this is undignified.", L"careful with my sleeves.",
    L"where are we going.", L"i would prefer to walk.",
    L"careful, now.", L"set me down.", L"my sleeves!", L"where are we going?" };
static const wchar_t *MI_THROWN[] = { L"...!", L"oh dear.", L"not again.",
    L"oh!", L"my goodness!" };
static const wchar_t *MI_LAND[] = { L"...ow.", L"careful.", L"...my hair.", L"that was unnecessary.", L"i'm alright.",
    L"that was careless.", L"hm. rough.",
    L"oh, my back." };
static const wchar_t *MI_GETUP[] = { L"...composure.", L"i'm fine. thank you.", L"let's not do that again.", L"hm.",
    L"i'm fine, truly.", L"let me fix my sleeves.", L"no harm done.", L"don't worry." };
static const wchar_t *MI_WAKE[] = { L"...hm? i'm awake.", L"you woke me.", L"...i was resting my eyes.",
    L"oh. i dozed off.", L"hm? yes?", L"what time is it?" };
static const wchar_t *MI_PET[] = { L"...thank you.", L"\x2665", L"that's nice.", L"...hm.", L"that's kind of you.",
    L"thank you.", L"that's kind.", L"...that's nice.", L"you're sweet.",
    L"that's soothing.", L"mm. thank you." };
static const wchar_t *MI_WAVE[] = { L"hello.", L"hi.", L"good to see you.",
    L"good day.", L"hello there." };
static const wchar_t *MI_HI[] = { L"hello.", L"i'm here.",
    L"i've arrived.", L"you wanted me?" };
static const wchar_t *MI_BYE[] = { L"goodbye.", L"take care.",
    L"rest well.", L"goodbye for now." };
static const wchar_t *MI_ZZZ[] = { L"...", L"zz.",
    L"...hm...", L"zz..." };
static const wchar_t *MI_WINDOW[] = { L"a nice view.", L"it's quite high.",
    L"a fine view.", L"i can watch everyone.", L"don't move it, please." };
static const wchar_t *MI_RIDE[] = { L"...we're moving.", L"please steady the window.",
    L"slowly, please.", L"oh, steady." };
static const wchar_t *MI_STARE[] = { L"can i help you?", L"...you're staring.", L"hello there.",
    L"is something on my face?", L"you're thinking hard." };
static const wchar_t *MI_HOP[] = { L"...hop.", L"is that enough?",
    L"there we are.", L"light steps." };
static const wchar_t *MI_MORNING[] = { L"good morning.", L"did you sleep well?" };
static const wchar_t *MI_NIGHT[] = { L"it's late. rest.", L"go to sleep soon.",
    L"it's late, dear.", L"go to bed soon." };
static const wchar_t *MI_COMFORT[] = { L"are you hurt?", L"let me see.", L"...are you alright?",
    L"here, sit a moment.", L"it's alright now." };
static const wchar_t *MI_TAG[] = { L"tag.", L"you're it.",
    L"your turn.", L"come along." };
static const wchar_t *MI_CATCH[] = { L"caught you.", L"got you.",
    L"there you are.", L"caught." };
static const wchar_t *MI_TAGEND[] = { L"that's enough.", L"i need to sit down.",
    L"enough running.", L"that was pleasant." };
static const wchar_t *MI_KNOCK[] = { L"...!", L"who threw that.", L"how rude.",
    L"please be careful.", L"oh my." };
static const wchar_t *MI_HUG[] = { L"come here.", L"a hug?",
    L"you look like you need this." };
static const wchar_t *MI_HUGBACK[] = { L"...\x2665", L"there, there.", L"hm. alright.",
    L"...thank you.", L"i needed that." };
static const wchar_t *MI_SHOT[] = { L"...!", L"how rude.", L"that hurt.", L"stop that.", L"...was that necessary?",
    L"my sleeves...", L"ngh.",
    L"that hurts.", L"stop, please.", L"how cruel.", L"...ow." };
static const wchar_t *MI_SCARED[] = { L"put that away.", L"...is that a gun.", L"everyone, behind me.", L"don't you dare.", L"stay calm.",
    L"not near the children.", L"please don't." };
static const wchar_t *MI_MOURN[] = { L"...", L"no...", L"please get up.", L"...why.", L"how could you.",
    L"...wake up.", L"i'm right here.", L"not like this." };
static const wchar_t *MI_REVIVE[] = { L"...i'm alright.", L"what happened?", L"hm. i'm back.", L"let's not do that again.",
    L"...oh. hello.", L"i'm back.", L"thank you." };
static const wchar_t *MI_PATCH[] = { L"thank you.", L"much better.", L"hm. that will do.",
    L"you're very gentle." };

/* ============================================================ Yottsu */
static const wchar_t *YO_IDLE[] = { L"hi hi hi!!", L"what are we doing today??", L"this is fun!!", L"dad!! look!!", L"mom!!", L"hehe",
    L"i'm bored!! play with me", L"wanna see a trick?", L"today is the best day!!", L"can we play tag??", L"i love it here!!",
    L"look at my horns!!", L"my tail is so cool", L"is it snack time?", L"hehehe", L"i'm so happy!!", L"where's dad??", L"where's mom??",
    L"aunt mia!!", L"let's go on an adventure!!", L"you're my favorite!!", L"wanna race??", L"i can jump really high!!", L"boop!",
    L"guess what guess what!!", L"i found a shiny!!", L"can i have a sticker??", L"i'm a dragon today!!", L"watch me spin!!", L"are we there yet??", L"i wanna go up high!!", L"let's build a fort!!", L"i drew you a picture!!", L"i ate a whole cookie!!", L"my tail wagged!!", L"who wants to race??", L"i'm not tired!!", L"story time??", L"i made a new friend!!", L"can i keep the cursor??", L"this window is my castle!!", L"i'm so brave!!", L"la la laaa!!", L"do you like my horns??", L"i can count to twenty!!", L"one two three jump!!", L"hi again!!", L"play play play!!",
    L"i lost my sock!!", L"can we get a puppy??", L"i'm the boss today!!", L"look i can spin twice!!", L"i'm a secret agent!!", L"the floor is lava!!", L"i made up a song!!", L"wanna be my sidekick??", L"i'm growing!! look!!", L"nobody move i'm counting!!", L"can i have a window of my own??", L"i love yams too!!", L"rawr!!", L"i'm sleepy. no i'm not!!" };
static const wchar_t *YO_CLICK[] = { L"hehe that tickles", L"hey!!", L"boop!", L"again!!", L"hehe again!!", L"you found me!!", L"tickle attack!!",
    L"hihi!!", L"poke poke back!!", L"that's my nose!!", L"yes??", L"hee hee",
    L"you got me!!", L"hehe stooop" };
static const wchar_t *YO_DRAG[] = { L"WHEEE", L"higher!!", L"we're flying!!", L"this is the best!!", L"spin me!!", L"WOOO",
    L"wheee up!!", L"higher higher!!", L"i'm flying!!", L"don't drop me!!" };
static const wchar_t *YO_THROWN[] = { L"WHEEEEE!!", L"i'm flying!!", L"YAHOO", L"woooo!!",
    L"WEEEEE!!", L"AGAIN!!", L"i'm a comet!!",
    L"LOOK AT MEEE" };
static const wchar_t *YO_LAND[] = { L"again!! again!!", L"ow hehe", L"i'm okay!!", L"that was awesome!!", L"do it again!!",
    L"oopsie!!", L"i didn't cry!!", L"owie...", L"i'm ok!!",
    L"boop. i'm down" };
static const wchar_t *YO_GETUP[] = { L"again!! again!!", L"i'm okay!!", L"that was so fun!!", L"hehe",
    L"all better!!", L"i'm tough!!" };
static const wchar_t *YO_WAKE[] = { L"i'm up!! i'm up!!", L"huh? morning!!", L"i'm awake!! what did i miss??",
    L"is it morning??", L"i wasn't napping!!", L"can we play now??" };
static const wchar_t *YO_PET[] = { L"hehe \x2665", L"more!!", L"\x2665\x2665\x2665", L"hehehe", L"i love you too!!", L"more pets!!",
    L"hehehe more!!", L"i love pats!!", L"you're the best!!", L"purr!!",
    L"yayyy pats!!", L"don't stop!!" };
static const wchar_t *YO_WAVE[] = { L"hiii!!", L"hello hello!!", L"heyyy!!",
    L"hiiii!!", L"look i'm waving!!" };
static const wchar_t *YO_HI[] = { L"hiii!!", L"i'm here!!", L"hello!!",
    L"it's me!!", L"i'm here yay!!" };
static const wchar_t *YO_BYE[] = { L"bye bye!!", L"see you later!!" };
static const wchar_t *YO_ZZZ[] = { L"zzz...", L"zzz... snacks...",
    L"zzz cookies...", L"zz dad..." };
static const wchar_t *YO_WINDOW[] = { L"i'm so tall now!!", L"look how high i am!!",
    L"my castle!!", L"look look!!" };
static const wchar_t *YO_RIDE[] = { L"WHEEE!!", L"faster faster!!",
    L"wheee it moves!!" };
static const wchar_t *YO_STARE[] = { L"hi!! hi!!", L"are you playing with me??", L"peekaboo!!",
    L"are we playing??" };
static const wchar_t *YO_HOP[] = { L"boing boing!!", L"higher!!", L"jump jump!!",
    L"watch me!!" };
static const wchar_t *YO_MORNING[] = { L"good morning!!", L"it's morning!! yay!!",
    L"wake up wake up!!" };
static const wchar_t *YO_NIGHT[] = { L"i'm not sleepy!!", L"is it bedtime?",
    L"five more minutes??", L"i'm not sleepy..." };
static const wchar_t *YO_COMFORT[] = { L"are you okay??", L"i'll kiss it better!!",
    L"does it hurt??", L"don't cry!!" };
static const wchar_t *YO_TAG[] = { L"tag!! you're it!!", L"tag!! hehe",
    L"you're it!!", L"can't catch me!!" };
static const wchar_t *YO_CATCH[] = { L"got you!!", L"caught you!! hehe",
    L"got youuu!!", L"i win!!" };
static const wchar_t *YO_TAGEND[] = { L"i'm tired!! that was fun!!", L"again later!!",
    L"again tomorrow!!", L"my legs are noodles!!" };
static const wchar_t *YO_KNOCK[] = { L"STRIKE!!", L"whoa!!", L"hehe ow!!",
    L"whoa hehe", L"bonk!!" };
static const wchar_t *YO_HUG[] = { L"hug!!", L"HUG!!", L"group hug!!",
    L"biiig hug!!", L"hug attack!!" };
static const wchar_t *YO_HUGBACK[] = { L"hehe \x2665", L"i love hugs!!",
    L"yaaay!!", L"squeezy!!" };
static const wchar_t *YO_SHOT[] = { L"OW!!", L"that hurts!!", L"why?? ;-;", L"MOOOM!!", L"DAD!!", L"owie owie",
    L"that's not a game!!", L"hey!! ;-;",
    L"owie!! no!!", L"that hurts!! ;-;", L"stop it!!", L"dad!! help!!" };
static const wchar_t *YO_SCARED[] = { L"is that a gun??", L"i'm scared!!", L"mom!!", L"dad!!", L"hide!!", L"don't shoot!!",
    L"i don't like it!!", L"put it down please!!" };
static const wchar_t *YO_MOURN[] = { L"wake up!! ;-;", L"no no no!!", L"...?", L"are you sleeping??", L"get up!!",
    L"wake up wake up!!", L"this is a bad game...", L"please? ;-;" };
static const wchar_t *YO_REVIVE[] = { L"i'm okay!!", L"what happened??", L"i had a weird dream", L"hehe i'm back!!",
    L"yay i'm back!!", L"i had a weird dream!!" };
static const wchar_t *YO_PATCH[] = { L"all better!!", L"thank you!!", L"bandaid!!",
    L"bandaid!! cool!!" };

/* generated by art/newlines.py: Brandon, Gabrielle, Cici, Elia, No Name */
static const wchar_t *BR_IDLE[] = { L"...hey.", L"i need a white monster", L"tired.", L"hm.", L"don't look at me like that", L"is it break time yet", L"coffee...", L"i have a shift later", L"...yottsu?", L"nice screen i guess", L"i'm fine.", L"sleepy", L"my hair is in my eyes again",
    L"...need sleep.", L"who drank my monster.", L"my feet hurt.", L"i could nap right here.", L"work was long.", L"is it friday.", L"hm. whatever.", L"don't make me walk.", L"i'm not grumpy.", L"...ok a little grumpy.", L"where's my hoodie.", L"five more hours.", L"too bright.", L"...did you eat.", L"one more monster won't hurt.", L"i should text back.", L"nah.", L"quiet is good.",
    L"...one more hour.", L"my charger's dead.", L"i'm good. probably." };
static const wchar_t *BR_CLICK[] = { L"...what.", L"hey.", L"stop.", L"ow.", L"i'm awake, i'm awake", L"yeah?",
    L"yes?", L"poke me again. see.", L"i'm busy doing nothing.", L"huh.", L"not now.",
    L"mm?" };
static const wchar_t *BR_DRAG[] = { L"put me down.", L"whoa-", L"...seriously?", L"i'm gonna be sick",
    L"down. please.", L"i'm too tired for this.", L"ok, where.", L"my monster!" };
static const wchar_t *BR_THROWN[] = { L"AAA-", L"why", L"not cool!!", L"ugh-",
    L"nope nope", L"WHY", L"oh come on" };
static const wchar_t *BR_LAND[] = { L"ow.", L"my back...", L"ugh.", L"...cool.",
    L"that's gonna bruise.", L"...ow man.", L"great.", L"i'm staying down." };
static const wchar_t *BR_GETUP[] = { L"i'm fine.", L"ugh.", L"...whatever.", L"that hurt.",
    L"i'm up. unfortunately.", L"...fine.", L"that woke me up." };
static const wchar_t *BR_WAKE[] = { L"huh... i was asleep", L"five more minutes", L"...what time is it",
    L"...what time is it.", L"am i late.", L"huh." };
static const wchar_t *BR_PET[] = { L"...thanks.", L"oh.", L"\x2665", L"that's... nice",
    L"...not bad.", L"don't tell anyone.", L"ok. keep going.", L"hm. thanks." };
static const wchar_t *BR_WAVE[] = { L"hey.", L"...hi.",
    L"sup.", L"...yo." };
static const wchar_t *BR_HI[] = { L"...hey.",
    L"...i'm here.", L"hey, what'd i miss." };
static const wchar_t *BR_BYE[] = { L"see ya.", L"bye.",
    L"clocking out.", L"later." };
static const wchar_t *BR_ZZZ[] = { L"zzz...", L"...",
    L"...monster...", L"zz... no overtime" };
static const wchar_t *BR_WINDOW[] = { L"high up here.", L"don't drop me.",
    L"decent spot.", L"good place to hide.", L"don't drag it." };
static const wchar_t *BR_RIDE[] = { L"whoa whoa", L"slow down...",
    L"cut it out.", L"i'm gonna hurl." };
static const wchar_t *BR_STARE[] = { L"...what?", L"you're staring.",
    L"what's up." };
static const wchar_t *BR_HOP[] = { L"hup.", L"...okay.",
    L"...didn't need to do that." };
static const wchar_t *BR_MORNING[] = { L"too early.", L"morning... coffee first",
    L"coffee first." };
static const wchar_t *BR_NIGHT[] = { L"should be asleep.", L"night shift vibes",
    L"go to sleep.", L"night shift vibes." };
static const wchar_t *BR_COMFORT[] = { L"you okay?", L"hey... you alright?",
    L"you good?", L"that looked rough.", L"here. sit." };
static const wchar_t *BR_TAG[] = { L"...fine. tag.", L"you're it.",
    L"you're it. i guess.", L"go on." };
static const wchar_t *BR_CATCH[] = { L"got you.", L"tag.",
    L"easy." };
static const wchar_t *BR_TAGEND[] = { L"i'm out of breath.", L"okay i give up",
    L"i'm done running.", L"ok break." };
static const wchar_t *BR_KNOCK[] = { L"ow!!", L"hey!",
    L"hey.", L"watch it." };
static const wchar_t *BR_HUG[] = { L"...c'mere.", L"hug?",
    L"...fine. hug.", L"c'mere." };
static const wchar_t *BR_HUGBACK[] = { L"...\x2665", L"oh. okay.",
    L"...thanks.", L"needed that." };
static const wchar_t *BR_SHOT[] = { L"ow!!", L"what the-", L"that HURT", L"why...",
    L"ow. seriously?", L"stop.", L"not funny.", L"that's a problem." };
static const wchar_t *BR_SCARED[] = { L"is that a gun??", L"nope.", L"put it down...", L"i just wanna go home",
    L"put it down.", L"whoa, chill." };
static const wchar_t *BR_MOURN[] = { L"...no.", L"hey. get up.", L"come on...",
    L"...no way.", L"don't do this." };
static const wchar_t *BR_REVIVE[] = { L"...what happened", L"i'm... okay?", L"ow.",
    L"...did i die.", L"i want a refund." };
static const wchar_t *BR_PATCH[] = { L"thanks.", L"better." };
static const wchar_t *GA_IDLE[] = { L"hmph.", L"what are you looking at?", L"don't touch my ears.", L"ugh, boring.", L"i want snacks.", L"my hair is perfect today.", L"fine.", L"...whatever.", L"is anyone even here?", L"this screen is okay i guess", L"hmm.",
    L"i'm so over this.", L"someone entertain me.", L"my tail needs brushing.", L"this place lacks style.", L"hmph, amateurs.", L"i deserve a snack.", L"don't stare at my ribbon.", L"i could run this desktop better.", L"who picked this wallpaper.", L"not that i care.", L"my nails are fine, thanks.", L"is that dust?", L"i'm obviously the cutest.", L"ugh, waiting." };
static const wchar_t *GA_CLICK[] = { L"hey!", L"don't poke me.", L"rude!", L"what?", L"hmph!",
    L"excuse me?", L"hands to yourself.", L"what now?", L"ugh, you.", L"manners!" };
static const wchar_t *GA_DRAG[] = { L"put me DOWN.", L"my ears!!", L"excuse me?!", L"ugh!!",
    L"unhand me!", L"careful with the hair!", L"this is kidnapping!", L"i'll bite!" };
static const wchar_t *GA_THROWN[] = { L"HEY!!", L"how DARE you", L"AAAA", L"my hair!!",
    L"NOT MY RIBBON", L"you're so dead!", L"eek!" };
static const wchar_t *GA_LAND[] = { L"ow!", L"ugh.", L"my skirt...", L"rude.",
    L"my knees!", L"that was on purpose. no.", L"ow ow ow.", L"unbelievable." };
static const wchar_t *GA_GETUP[] = { L"hmph.", L"i'm fine. obviously.", L"never again.", L"...ow.",
    L"i meant to do that.", L"don't you dare laugh." };
static const wchar_t *GA_WAKE[] = { L"wha- i was napping!", L"hmph. awake.", L"five more minutes...",
    L"i was resting my eyes.", L"who woke me?!", L"what!" };
static const wchar_t *GA_PET[] = { L"...okay, maybe that's nice.", L"\x2665", L"hmph... fine.", L"don't stop.",
    L"...acceptable.", L"don't stop. i mean whatever.", L"hmph. nice.", L"purr... no." };
static const wchar_t *GA_WAVE[] = { L"hi.", L"hey.",
    L"hi, i guess.", L"oh, it's you." };
static const wchar_t *GA_HI[] = { L"hmph. hi.",
    L"you may greet me.", L"i've arrived." };
static const wchar_t *GA_BYE[] = { L"bye.", L"later.",
    L"finally.", L"don't miss me." };
static const wchar_t *GA_ZZZ[] = { L"zzz", L"...mm",
    L"hmph... zz", L"mm... snacks" };
static const wchar_t *GA_WINDOW[] = { L"nice view.", L"i like it up here.",
    L"i look great up here.", L"my window now.", L"don't minimize me!" };
static const wchar_t *GA_RIDE[] = { L"whoa!", L"careful!!",
    L"stop it this instant!", L"my hair!" };
static const wchar_t *GA_STARE[] = { L"...what?", L"stop staring.",
    L"like what you see?", L"quit gawking." };
static const wchar_t *GA_HOP[] = { L"hop!", L"boing.",
    L"graceful, right?", L"watch and learn." };
static const wchar_t *GA_MORNING[] = { L"morning. ugh.", L"too early...",
    L"don't talk to me yet.", L"morning, i suppose." };
static const wchar_t *GA_NIGHT[] = { L"sleepy...", L"it's late.",
    L"beauty sleep time.", L"it's late, idiot." };
static const wchar_t *GA_COMFORT[] = { L"are you okay?", L"hey... you hurt?",
    L"are you hurt? not that i care.", L"get up, dummy.", L"here, let me see." };
static const wchar_t *GA_TAG[] = { L"tag! you're it!", L"catch me if you can.",
    L"you're it, slowpoke.", L"as if you'd catch me." };
static const wchar_t *GA_CATCH[] = { L"got you!", L"tag!",
    L"ha! got you.", L"too easy." };
static const wchar_t *GA_TAGEND[] = { L"i win. obviously.", L"okay okay i'm tired",
    L"i won. obviously.", L"no more running." };
static const wchar_t *GA_KNOCK[] = { L"HEY!", L"watch it!",
    L"watch where you're going!", L"hey!!" };
static const wchar_t *GA_HUG[] = { L"...fine. hug.", L"c'mere.",
    L"only once.", L"come here, dummy." };
static const wchar_t *GA_HUGBACK[] = { L"...\x2665", L"hmph. okay.",
    L"...hmph. thanks.", L"don't get used to it." };
static const wchar_t *GA_SHOT[] = { L"OW!!", L"are you serious?!", L"that hurt!!", L"my dress!!",
    L"how DARE you!", L"ow!! stop!", L"my outfit!", L"that hurts, jerk!" };
static const wchar_t *GA_SCARED[] = { L"is that a GUN?!", L"no no no", L"put that away!!", L"eek!",
    L"put that down!", L"don't point it here!" };
static const wchar_t *GA_MOURN[] = { L"no...", L"get up!!", L"this isn't funny!",
    L"get up, you idiot...", L"this isn't funny.", L"please." };
static const wchar_t *GA_REVIVE[] = { L"...what happened?", L"ugh, my head", L"hmph. i'm fine.",
    L"ugh, my hair.", L"i'm back. rejoice." };
static const wchar_t *GA_PATCH[] = { L"thanks.", L"better. i guess.",
    L"not bad.", L"...thank you." };
static const wchar_t *CI_IDLE[] = { L":3", L"hiii :3", L"hehe", L"box head gang", L"i'm a fox in a box!", L"yay!!", L"boop", L"what are we doing? :3", L"i love it here!!", L"snack time?", L":D", L"wiggle wiggle", L"everyone say hi!!",
    L"wag wag :3", L"who wants to play", L"i made a box fort", L"beep boop fox", L"my ears go flop", L"i'm comfy :D", L"let's hang out!!", L"found a crumb", L"zoomies soon", L"today is sparkly", L"i like you guys :3", L"sniff sniff", L"wanna see my tail", L"is it treat time", L"la de da", L"i'm a good fox", L"corner nap? :3", L"what's that window" };
static const wchar_t *CI_CLICK[] = { L"boop! :3", L"hehe hi!", L"eep!", L"hey!! :3", L"what what?",
    L"hi hi :3", L"pokey!", L"yip!", L"that's my box!", L"hehe stoppp" };
static const wchar_t *CI_DRAG[] = { L"wheee!!", L"up up up!", L"my tail!!", L"flying fox!",
    L"i'm airborne :D", L"careful with the box", L"where to??", L"whoaaa" };
static const wchar_t *CI_THROWN[] = { L"WHEEEE", L"aaaa :3", L"flying!!", L"yippee!!",
    L"yipe!!", L"fox rocket!!", L"AAA :3" };
static const wchar_t *CI_LAND[] = { L"oof!", L"hehe ow", L"i'm okay!!", L"boing!",
    L"ouchie :3", L"my box!", L"soft landing... not", L"oof oof" };
static const wchar_t *CI_GETUP[] = { L"again!! :3", L"i'm okay!", L"hehe", L"that was fun!",
    L"all good :3", L"shake it off", L"again again" };
static const wchar_t *CI_WAKE[] = { L"huh? :3", L"i'm up i'm up!", L"mmm... hi",
    L"i was dreaming of snacks", L"hiii" };
static const wchar_t *CI_PET[] = { L"\x2665", L"hehe :3", L"more pls!!", L"\x2665\x2665", L"purr... wait",
    L"purr :3", L"right there", L"i love scritches", L"hehehe" };
static const wchar_t *CI_WAVE[] = { L"hiii!!", L"hello hello!",
    L"haiii", L":3 hi" };
static const wchar_t *CI_HI[] = { L"hiii :3",
    L"it's cici!!", L"i'm heree" };
static const wchar_t *CI_BYE[] = { L"byeee \x2665", L"see you!!",
    L"bai bai :3", L"see u soon" };
static const wchar_t *CI_ZZZ[] = { L"zzz :3", L"mmm...",
    L"yip... zz", L"zz :3" };
static const wchar_t *CI_WINDOW[] = { L"so high!!", L"look at me!!",
    L"so high :3", L"my new den", L"pretty view" };
static const wchar_t *CI_RIDE[] = { L"wheee!", L"faster!!",
    L"wheee wobbly", L"hold still pls" };
static const wchar_t *CI_STARE[] = { L"hi? :3", L"hehe you're looking at me",
    L":3?", L"u looking at me" };
static const wchar_t *CI_HOP[] = { L"boing!", L"hop hop :3",
    L"pounce!", L"hop hop" };
static const wchar_t *CI_MORNING[] = { L"good morning!! :3", L"morning!!",
    L"morningg :3", L"sun is up!!" };
static const wchar_t *CI_NIGHT[] = { L"sleepy fox...", L"night night :3",
    L"sleepy fox", L"curl up time" };
static const wchar_t *CI_COMFORT[] = { L"are you okay?? ;-;", L"aww come here",
    L"u ok?? :c", L"i'll sit with u", L"boop to heal" };
static const wchar_t *CI_TAG[] = { L"tag!! you're it :3", L"can't catch me!",
    L"tag :3", L"chase me!!" };
static const wchar_t *CI_CATCH[] = { L"gotcha!!", L"tag! :3",
    L"pounced u", L"gotcha :D" };
static const wchar_t *CI_TAGEND[] = { L"hehe that was fun!", L"okay i'm tired :3",
    L"fox is tired", L"that was fun :3" };
static const wchar_t *CI_KNOCK[] = { L"eep!!", L"bonk!",
    L"eep!", L"bonk" };
static const wchar_t *CI_HUG[] = { L"hug!!", L"huggies :3",
    L"fox hug!!", L"squish" };
static const wchar_t *CI_HUGBACK[] = { L"\x2665", L"hehe \x2665",
    L"cozy :3", L"yay" };
static const wchar_t *CI_SHOT[] = { L"OW!! ;-;", L"eep!!", L"why?? ;-;", L"that hurts!!",
    L"ow!! :c", L"that's mean", L"my fur!", L"stoppp" };
static const wchar_t *CI_SCARED[] = { L"eep!!", L"scary!!", L"hide!!", L"no shooting!! ;-;",
    L"scary!! put it away", L"nuh uh :c" };
static const wchar_t *CI_MOURN[] = { L"no no no ;-;", L"wake up!!", L"...?",
    L"wake up pls :c", L"don't go", L"i'll stay" };
static const wchar_t *CI_REVIVE[] = { L"i'm back!! :3", L"huh? hi!!", L"what happened? :3",
    L"i'm back :3", L"whoa" };
static const wchar_t *CI_PATCH[] = { L"thank you!! :3", L"all better!",
    L"thankiu :3", L"all fixed" };
static const wchar_t *EL_IDLE[] = { L"hehe...", L"i'm watching~", L"don't mind me~", L"such a lovely screen~", L"tea time? \x2665", L"how quiet~", L"hm hm hm~", L"so many little windows~", L"what a nice day for it~", L"smile~",
    L"my, my~", L"how amusing~", L"i wonder what you're typing~", L"don't stop on my account~", L"the little ones are lively~", L"i do love secrets~", L"fufu~", L"you seem tired, dear~", L"shall i sing~?", L"such a busy screen~", L"i see everything~", L"be a good one~", L"a lovely afternoon~", L"i'm not up to anything~" };
static const wchar_t *EL_CLICK[] = { L"ara~?", L"careful~", L"hehe, yes?", L"do you need something~?",
    L"yes, dear~?", L"my, how forward~", L"poke poke yourself~", L"hmm~?" };
static const wchar_t *EL_DRAG[] = { L"oh my~", L"how bold~", L"put me down, darling~",
    L"carrying me off~?", L"gently, sweetie~", L"how exciting~" };
static const wchar_t *EL_THROWN[] = { L"how rude~!", L"hehe~!", L"oh dear~",
    L"goodness~!", L"oh, you'll pay~", L"wheee~" };
static const wchar_t *EL_LAND[] = { L"my dress~", L"ow~", L"clumsy~",
    L"that smarts~", L"my poor knees~", L"not very nice~" };
static const wchar_t *EL_GETUP[] = { L"how embarrassing~", L"hehe~", L"i'm fine, darling~",
    L"i'm quite alright~", L"how undignified~", L"fufu, again~?" };
static const wchar_t *EL_WAKE[] = { L"mm~? awake now~", L"you woke me~",
    L"hm~? morning already", L"did i drift off~", L"yes, dear~?" };
static const wchar_t *EL_PET[] = { L"hehe~", L"\x2665", L"how sweet~",
    L"oh, you spoil me~", L"lovely~ \x2665", L"don't stop~" };
static const wchar_t *EL_WAVE[] = { L"hello~", L"hi hi~",
    L"yoo-hoo~", L"hello, dears~" };
static const wchar_t *EL_HI[] = { L"hello, darling~",
    L"did you miss me~?", L"i'm back~" };
static const wchar_t *EL_BYE[] = { L"bye bye~", L"see you soon~",
    L"ta-ta~", L"until next time~" };
static const wchar_t *EL_ZZZ[] = { L"zzz~", L"...",
    L"fufu... zz", L"mm~" };
static const wchar_t *EL_WINDOW[] = { L"a lovely view~", L"up here~",
    L"what a perch~", L"i can spy from here~" };
static const wchar_t *EL_RIDE[] = { L"wheee~", L"oh my~",
    L"oh my, so rough~", L"steady, dear~" };
static const wchar_t *EL_STARE[] = { L"see something you like~?", L"hehe~?",
    L"see something nice~?", L"my eyes are up here~" };
static const wchar_t *EL_HOP[] = { L"hop~", L"hehe~",
    L"up we go~", L"hup~" };
static const wchar_t *EL_MORNING[] = { L"good morning~", L"early bird~",
    L"good morning, sweetie~" };
static const wchar_t *EL_NIGHT[] = { L"the best hours~", L"such a lovely night~",
    L"bedtime, dear~", L"sweet dreams soon~" };
static const wchar_t *EL_COMFORT[] = { L"are you hurt~?", L"poor thing~",
    L"there, there~", L"did it hurt, sweetie~?" };
static const wchar_t *EL_TAG[] = { L"catch me~", L"you're it~",
    L"catch me if you can~", L"you're it, dear~" };
static const wchar_t *EL_CATCH[] = { L"caught you~", L"tag~",
    L"found you~", L"got you~ \x2665" };
static const wchar_t *EL_TAGEND[] = { L"how fun~", L"enough for now~",
    L"enough games~" };
static const wchar_t *EL_KNOCK[] = { L"oof~!", L"how rude~",
    L"careful, now~", L"my my~" };
static const wchar_t *EL_HUG[] = { L"come here~", L"a hug~?",
    L"come to me~", L"a squeeze~" };
static const wchar_t *EL_HUGBACK[] = { L"\x2665", L"hehe~",
    L"so warm~", L"fufu, thank you~" };
static const wchar_t *EL_SHOT[] = { L"ow~!", L"how rude~", L"that stings~", L"my dress~!",
    L"how very rude~", L"that hurts, you know~", L"you'll regret that~", L"ow~" };
static const wchar_t *EL_SCARED[] = { L"oh my~", L"how violent~", L"put that away, darling~",
    L"let's put that away~", L"now, now~" };
static const wchar_t *EL_MOURN[] = { L"...oh.", L"not like this~", L"get up, sweetie~",
    L"wake up, dear...", L"this isn't amusing.", L"please~" };
static const wchar_t *EL_REVIVE[] = { L"hehe~ i'm back~", L"what happened~?",
    L"i'm back, sweeties~", L"what a nap~" };
static const wchar_t *EL_PATCH[] = { L"thank you~", L"how kind~",
    L"aren't you kind~", L"much better~" };
static const wchar_t *NN_IDLE[] = { L"huh?", L"where am i", L"the floor is so nice", L"what's going on", L"i forgot", L"hehe... dirt", L"hm?", L"clockwise...", L"is it tuesday", L"pretty lights", L"i like this rock", L"...wait what",
    L"what was i doing", L"is this a screen", L"i like the corner", L"the sky is a rectangle", L"i have pockets? no", L"um", L"i counted a bug", L"do i live here", L"that window is big", L"i'm a guy", L"floor. nice.", L"who's that", L"i think it's later", L"hum hum", L"where's my name",
    L"is this mine", L"i found a corner", L"wait who are you", L"the clock talks" };
static const wchar_t *NN_CLICK[] = { L"huh?", L"wh-what?", L"hi?", L"oh. hello", L"?",
    L"oh", L"me?", L"that's me i think", L"hm",
    L"hey...?" };
static const wchar_t *NN_DRAG[] = { L"wheee", L"where are we going", L"oh i'm floating", L"huh",
    L"up we go i guess", L"is this normal", L"bye floor", L"neat" };
static const wchar_t *NN_THROWN[] = { L"wooo", L"huh-", L"oh no", L"flying",
    L"whoa", L"i'm a bird", L"AAA?" };
static const wchar_t *NN_LAND[] = { L"ow", L"oh. floor", L"hehe", L"the ground!",
    L"there's the floor", L"oof", L"that was new", L"i'm flat" };
static const wchar_t *NN_GETUP[] = { L"where was i", L"huh", L"hehe", L"i'm okay",
    L"what happened", L"i'm ok probably", L"standing. good." };
static const wchar_t *NN_WAKE[] = { L"huh? who", L"was i asleep", L"oh. hi",
    L"was it a dream", L"huh?" };
static const wchar_t *NN_PET[] = { L"oh...", L"\x2665", L"hehe", L"nice",
    L"that's nice", L"more?", L"warm" };
static const wchar_t *NN_WAVE[] = { L"hi", L"hello?",
    L"oh, hey" };
static const wchar_t *NN_HI[] = { L"huh? hi",
    L"am i here", L"hi i think" };
static const wchar_t *NN_BYE[] = { L"bye...?", L"see you",
    L"ok bye?", L"where do i go" };
static const wchar_t *NN_ZZZ[] = { L"zzz", L"...",
    L"zz... rock", L"mm floor" };
static const wchar_t *NN_WINDOW[] = { L"so high", L"i can see everything",
    L"i'm on a thing", L"it's high", L"whose window" };
static const wchar_t *NN_RIDE[] = { L"wheee", L"we're moving",
    L"it moves", L"whoaa" };
static const wchar_t *NN_STARE[] = { L"...hi?", L"huh?",
    L"do i know you", L"hi?" };
static const wchar_t *NN_HOP[] = { L"boing", L"hehe",
    L"hop?", L"i did a jump" };
static const wchar_t *NN_MORNING[] = { L"is it morning", L"sun!",
    L"bright" };
static const wchar_t *NN_NIGHT[] = { L"is it night", L"stars...",
    L"dark now", L"night i think" };
static const wchar_t *NN_COMFORT[] = { L"are you okay?", L"huh? you fell",
    L"you fell", L"are you ok?", L"floor got you" };
static const wchar_t *NN_TAG[] = { L"tag?", L"you're it?",
    L"you're it? what's it", L"run?" };
static const wchar_t *NN_CATCH[] = { L"got you?", L"tag!",
    L"oh i got you", L"did i win" };
static const wchar_t *NN_TAGEND[] = { L"wait what were we doing", L"i forgot the rules",
    L"done?" };
static const wchar_t *NN_KNOCK[] = { L"oof", L"huh?!",
    L"bonk", L"oh" };
static const wchar_t *NN_HUG[] = { L"hug?", L"oh. hug",
    L"here" };
static const wchar_t *NN_HUGBACK[] = { L"...\x2665", L"hehe",
    L"oh. nice", L"thanks?" };
static const wchar_t *NN_SHOT[] = { L"ow?", L"huh-", L"that hurt", L"what was that",
    L"that hurts", L"why", L"no" };
static const wchar_t *NN_SCARED[] = { L"loud!!", L"huh?!", L"what's that",
    L"i don't like it" };
static const wchar_t *NN_MOURN[] = { L"huh? wake up", L"...?", L"are you sleeping?",
    L"hello? wake up", L"oh no", L"don't sleep there" };
static const wchar_t *NN_REVIVE[] = { L"huh? where am i", L"hi again",
    L"i came back", L"huh. ok" };
static const wchar_t *NN_PATCH[] = { L"oh. thanks", L"nice",
    L"oh, thanks", L"fixed me" };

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
static const wchar_t *TR_IDLE[] = { L"bro", L"i'm so bored", L"why is it like this", L"where are they", L"wait what", L"i dont even know", L"ok", L"like", L"i know right bro", L"lets just watch something", L"genuinely an ad every 30 seconds", L"why is there no audio", L"bro i'm lazy", L"i dont feel like it", L"what time is it", L"its like 10pm for you right", L"hold on", L"did i save that", L"why wont it work", L"it worked like 5 minutes ago", L"who broke this", L"bro my code is so bad", L"i'll fix it later", L"one sec", L"i need to push this", L"why is my commit like 40 files", L"rip", L"i'm hungry", L"dont check my other repos tho lol", L"div", L"holy", L"wait nvm", L"what even is this error", L"bro its 2am", L"i should sleep", L"whatever i can just do it myself", L"a lot of times bro", L"lol", L"this is taking forever", L"fr", L"no way", L"its fine",
    L"bro what", L"i literally cant", L"im so cooked", L"who opened 40 tabs", L"my wifi is so bad", L"wait let me check", L"that's crazy", L"i'm not even doing anything", L"yo anyone wanna play", L"i should eat something", L"i'll do it tomorrow", L"nah cause why", L"it was a typo", L"works on my machine", L"i think i broke it", L"ok i fixed it", L"no i didn't", L"this is fine", L"ngl im tired", L"bro the fan is so loud", L"i forgot what i was doing", L"one more video", L"ok last one", L"where's my charger", L"it's giving lag", L"i'm lowkey hungry", L"did u star my repo", L"jk unless", L"bro focus", L"we ball", L"mb", L"huh", L"actually nvm", L"that's so real", L"i'm built different. like worse", L"my sleep schedule is gone", L"brb", L"ok back", L"this app is weird", L"i like it tho",
    L"bro my code compiled first try im scared", L"there's no way", L"who pushed to main", L"that was me wasn't it", L"i'm gonna touch grass. tomorrow", L"the ai is cooking", L"the ai is not cooking", L"i need a new chair", L"my back is so old", L"i have 3 percent", L"where's the mute button", L"i'm bored bored", L"yo this window is huge", L"i can see your tabs", L"why is there a github tab open", L"did you follow me yet", L"just saying", L"nah i'm joking", L"unless", L"that's on me", L"bro i'm literally a roblox guy", L"my avatar goes hard", L"i should change my fit", L"hold up", L"lemme think", L"i forgot", L"ok so basically", L"whatever it works", L"don't touch anything", L"it's working don't ask why", L"rip my grades", L"i have homework", L"i'm not doing the homework", L"one game then sleep", L"that's five games", L"chat is this real", L"i'm so hungry bro" };
static const wchar_t *TR_CLICK[] = { L"bro", L"what", L"stop lol", L"ow", L"why", L"what do you want", L"my finger slipped", L"hey", L"dude", L"bro stop", L"ok that hurt", L"im busy", L"what is it",
    L"huh", L"yo", L"chill", L"quit it lol", L"why me", L"stoppp", L"ok ok", L"u good?", L"bro what did i do",
    L"what now", L"ok i felt that", L"you're weird", L"bro i'm trying to chill" };
static const wchar_t *TR_DRAG[] = { L"bro put me down", L"bro what", L"wait wait wait", L"why", L"dude", L"let go", L"this is so dumb", L"where are you taking me", L"bro i'm working", L"ok ok ok",
    L"nah nah nah", L"put me back", L"bro this is illegal", L"ok this is high", L"my hair bro", L"im gonna fall",
    L"ok i get it", L"you can let go now", L"bro the height" };
static const wchar_t *TR_THROWN[] = { L"BRO", L"AAAA", L"WHY", L"holy", L"dude no", L"rip", L"WAIT", L"oh no",
    L"NOOO", L"BRUH", L"I CANT", L"HELP", L"MY BAD",
    L"WHY ME" };
static const wchar_t *TR_LAND[] = { L"ow", L"bro", L"ok that hurt", L"why", L"my back", L"rip", L"dude", L"i felt that",
    L"oof", L"im cooked", L"that's crazy", L"pain", L"why bro" };
static const wchar_t *TR_GETUP[] = { L"ok i'm good", L"im fine", L"that hurt lol", L"bro why", L"ok", L"i'm up", L"whatever",
    L"i'm alive", L"lol ok", L"that was wild", L"don't do that again", L"i'm chillin" };
static const wchar_t *TR_WAKE[] = { L"wait what", L"huh", L"what time is it", L"how long was i out", L"i'm up", L"bro", L"ok i'm awake",
    L"huh wha", L"i wasn't sleeping", L"did i miss it", L"yo" };
static const wchar_t *TR_PET[] = { L"ok that's nice", L"lol thanks", L"bro", L"hhahah", L"ok", L"thats kinda nice", L"dont stop", L"aw",
    L"ok W", L"that's lowkey nice", L"keep going ig", L"u real for that", L"hehe",
    L"not gonna lie W", L"ok i'll allow it" };
static const wchar_t *TR_WAVE[] = { L"yo", L"hey", L"sup", L"hi guys",
    L"ayo", L"what's good" };
static const wchar_t *TR_HI[] = { L"yo", L"hey guys", L"sup", L"ok i'm here", L"hey",
    L"i'm back", L"what'd i miss" };
static const wchar_t *TR_BYE[] = { L"ok bye", L"rip", L"gn", L"later", L"i'm out",
    L"cya", L"ight bet" };
static const wchar_t *TR_ZZZ[] = { L"zzz", L"mmm", L"...", L"zzz bro",
    L"zzz... push...", L"mm no" };
static const wchar_t *TR_WINDOW[] = { L"i'm up here lol", L"nice view", L"bro look", L"high up", L"this is my window now",
    L"king of the window", L"bro i'm so high up", L"don't close it" };
static const wchar_t *TR_RIDE[] = { L"bro this is fast", L"wait slow down", L"lol", L"this is dumb",
    L"stopp", L"i'm getting sick", L"bro the window" };
static const wchar_t *TR_STARE[] = { L"bro?", L"what", L"you need something", L"why are you looking at me", L"lol what",
    L"huh??", L"bro stop looking", L"u ok" };
static const wchar_t *TR_HOP[] = { L"bro", L"lol", L"ok", L"wait", L"here we go",
    L"watch this", L"parkour", L"sheesh" };
static const wchar_t *TR_MORNING[] = { L"morning", L"ugh its early", L"gm guys", L"i need coffee",
    L"why am i up", L"morning ig", L"bro it's so early" };
static const wchar_t *TR_NIGHT[] = { L"its so late", L"bro its 12am", L"why am i still awake", L"i should sleep", L"its midnight",
    L"it's 3am bro", L"one more hour", L"i'm not sleeping yet" };
static const wchar_t *TR_COMFORT[] = { L"you good?", L"bro you ok", L"its fine", L"rip", L"its ok dude",
    L"u good bro", L"that looked bad", L"i got u", L"walk it off" };
static const wchar_t *TR_TAG[] = { L"ur it", L"catch me", L"tag lol", L"you're slow",
    L"ur it loser", L"can't catch this" };
static const wchar_t *TR_CATCH[] = { L"got you", L"tag", L"ur it bro", L"too easy",
    L"gottem", L"ez" };
static const wchar_t *TR_TAGEND[] = { L"ok i'm done", L"bro i'm tired", L"ok that was fun", L"gg",
    L"ok i'm cooked", L"rematch later" };
static const wchar_t *TR_KNOCK[] = { L"bro", L"ow", L"watch it", L"hey", L"my bad",
    L"yo", L"my fault", L"bro watch out" };
static const wchar_t *TR_HUG[] = { L"come here lol", L"bro group hug", L"hug", L"ok",
    L"fine come here", L"bro hug" };
static const wchar_t *TR_HUGBACK[] = { L"ok thanks", L"aw", L"lol", L"bro",
    L"real", L"appreciate u", L"ok that's nice" };
static const wchar_t *TR_SHOT[] = { L"BRO", L"ow why", L"what the", L"stop", L"dude stop", L"WHY", L"ow",
    L"CHILL", L"bro why me", L"that actually hurts", L"ur so mean", L"OW", L"stop fr" };
static const wchar_t *TR_SCARED[] = { L"bro stop", L"wait wait", L"no", L"dude what", L"this is not ok",
    L"put it down bro", L"not funny", L"yo chill", L"i'm sorry??" };
static const wchar_t *TR_MOURN[] = { L"no way", L"bro...", L"wake up", L"rip", L"not like this", L"dude",
    L"bro get up", L"nah no way", L"come on man", L"this aint funny" };
static const wchar_t *TR_REVIVE[] = { L"wait what happened", L"i'm back", L"ow", L"huh", L"ok i'm up",
    L"i respawned", L"how long was i gone", L"that was weird" };
static const wchar_t *TR_PATCH[] = { L"thanks bro", L"ok thanks", L"appreciate it", L"ty",
    L"W healer", L"ty ty" };

/* ============================================================ Circuit: lowercase, chill, a doom modder who plays chess; caps when something is wrong */
static const wchar_t *CT_IDLE[] = { L"man why do i feel like i drank an entire queen bottle rn", L"i lowkey love me some project brutality", L"brutal doom is the best mod and i will not be taking questions", L"wait is it my move", L"bro i just need one more mod", L"why is this wad crashing", L"i should stop modding and sleep", L"you left your queen undefended", L"free lunch bro", L"who touched my load order", L"one more map", L"hold on i'm testing something", L"lowkey the pistol start is the best way to play", L"my visor is not a blindfold btw", L"i can see fine", L"did anyone check moddb", L"chess time?", L"bro this bandage itches", L"i'm just vibing", L"gg", L"hmm", L"wait what was i doing",
    L"who wants to run some wads", L"my build is cracked", L"i just installed six mods at once", L"one of them is definitely broken", L"the soundtrack goes hard", L"rip and tear bro", L"knight to f3 type beat", L"i've been theory crafting", L"free lunch is served", L"i can't find my glasses. i don't wear glasses", L"bro the framerate", L"i should back up my saves", L"i will not back up my saves", L"that's a blunder", L"castle your king bro", L"hold on downloading", L"my arm is acting up", L"chill day honestly", L"lowkey need a drink of water", L"doom runs on this probably", L"bet it runs on a toaster", L"i'm so good at this game. lying", L"someone play me", L"gg in advance", L"where's trey",
    L"the wad is loading", L"i'm stuck on map 7", L"that secret was behind the wall obviously", L"hump every wall bro", L"i got three keycards and no door", L"my build order is chaos", L"i love a good shotgun sound", L"chess is just slow doom", L"doom is just fast chess", L"i'm theorizing", L"bro what if the floor is a mod", L"i need more ammo irl", L"someone updated my stuff", L"i hate updates", L"wait that's actually sick", L"peak gaming", L"mid gaming", L"i'm on a win streak of zero", L"check your king safety", L"i hung my queen again", L"that's a fork", L"the pawn did nothing wrong", L"i need snacks and a save point", L"brb alt f4", L"nah i'm kidding", L"lowkey proud of my load order", L"ten more minutes" };
static const wchar_t *CT_CLICK[] = { L"bro", L"what", L"hey", L"ow", L"stop lol", L"why", L"you good?", L"i can see you btw", L"that's my bad arm", L"dude",
    L"huh", L"yo", L"what's good", L"careful", L"i felt that lol", L"not the visor", L"quit",
    L"scanning", L"yes chief" };
static const wchar_t *CT_DRAG[] = { L"bro put me down", L"wait wait", L"where are we going", L"this is not in my load order", L"dude", L"let go lol", L"i can't even see where we're going", L"ok ok ok",
    L"hey hey hey", L"i have a game going", L"my mods", L"put me on a good square", L"too high bro",
    L"unhand the gamer" };
static const wchar_t *CT_THROWN[] = { L"BRO", L"AAAA", L"WAIT", L"HOLY", L"DUDE NO", L"oh no", L"WHY",
    L"CHECK PLEASE", L"NOOO", L"MY SAVES", L"BRUTAL",
    L"NOT THE RUN" };
static const wchar_t *CT_LAND[] = { L"ow", L"bro", L"ok that hurt", L"why", L"my arm", L"i felt that", L"free lunch for the floor",
    L"ouch", L"crashed to desktop", L"that's a corrupted save", L"my back bro", L"critical hit",
    L"lost all my armor" };
static const wchar_t *CT_GETUP[] = { L"i'm good", L"ok i'm fine", L"that hurt lol", L"bro why", L"ok", L"i'm up",
    L"reloading save", L"that was brutal", L"back in it",
    L"still got one hp" };
static const wchar_t *CT_WAKE[] = { L"huh", L"wait what", L"is it my move", L"how long was i out", L"i'm up", L"bro",
    L"huh what", L"is it my turn" };
static const wchar_t *CT_PET[] = { L"ok that's nice", L"lol thanks", L"bro", L"lowkey that's kinda nice", L"aw", L"dont stop",
    L"ok that's chill", L"nice", L"don't stop lol", L"you're a real one",
    L"heal tick", L"W pets" };
static const wchar_t *CT_WAVE[] = { L"yo", L"hey", L"sup", L"hi",
    L"ayy", L"what's up" };
static const wchar_t *CT_HI[] = { L"yo", L"hey guys", L"sup", L"ok i'm here",
    L"circuit's here", L"yo what'd i miss" };
static const wchar_t *CT_BYE[] = { L"later", L"gn", L"ok bye", L"i'm out",
    L"gg go next", L"later bro" };
static const wchar_t *CT_ZZZ[] = { L"zzz", L"mmm", L"...", L"zzz bro",
    L"zz... checkmate...", L"mm mods" };
static const wchar_t *CT_WINDOW[] = { L"nice view", L"bro look", L"high up", L"this is my window now",
    L"high ground", L"sniper spot", L"don't alt tab me" };
static const wchar_t *CT_RIDE[] = { L"bro this is fast", L"wait slow down", L"lol",
    L"lag spike", L"stop it lol" };
static const wchar_t *CT_STARE[] = { L"bro?", L"what", L"you need something", L"lol what",
    L"you analyzing me" };
static const wchar_t *CT_HOP[] = { L"bro", L"lol", L"ok", L"here we go",
    L"rocket jump", L"hup" };
static const wchar_t *CT_MORNING[] = { L"morning", L"ugh its early", L"i need coffee", L"gm",
    L"morning bro", L"i did not sleep" };
static const wchar_t *CT_NIGHT[] = { L"its so late", L"one more map then sleep", L"bro its midnight",
    L"one more level", L"it's so late" };
static const wchar_t *CT_COMFORT[] = { L"you good?", L"its fine", L"its ok dude", L"you left your queen undefended but we move",
    L"you good bro", L"that was a blunder", L"i got you" };
static const wchar_t *CT_TAG[] = { L"ur it", L"catch me", L"tag lol", L"you're slow",
    L"you're it", L"catch these hands. gently",
    L"loot me if you can" };
static const wchar_t *CT_CATCH[] = { L"got you", L"tag", L"ur it bro", L"free lunch",
    L"gotcha", L"forked you" };
static const wchar_t *CT_TAGEND[] = { L"ok i'm done", L"bro i'm tired", L"ok that was fun", L"gg",
    L"i'm out of stamina" };
static const wchar_t *CT_KNOCK[] = { L"bro", L"ow", L"watch it", L"my bad",
    L"friendly fire" };
static const wchar_t *CT_HUG[] = { L"come here lol", L"group hug", L"hug", L"ok",
    L"bro hug", L"c'mere" };
static const wchar_t *CT_HUGBACK[] = { L"ok thanks", L"aw", L"lol", L"bro",
    L"thanks man", L"real" };
static const wchar_t *CT_SHOT[] = { L"BRO", L"ow why", L"what the", L"stop", L"DUDE STOP", L"WHY",
    L"that's not doom bro", L"ow", L"team killer", L"stop lol", L"my health bar", L"medkit please" };
static const wchar_t *CT_SCARED[] = { L"bro stop", L"wait wait", L"no", L"this is not ok", L"DO NOT DO THAT",
    L"whoa put it down", L"not irl bro", L"no no" };
static const wchar_t *CT_MOURN[] = { L"no way", L"bro...", L"wake up", L"not like this", L"worst mistake of my life",
    L"respawn bro", L"get up man", L"press f" };
static const wchar_t *CT_REVIVE[] = { L"wait what happened", L"i'm back", L"ow", L"huh", L"ok i'm up",
    L"iddqd baby", L"respawned" };
static const wchar_t *CT_PATCH[] = { L"thanks bro", L"ok thanks", L"appreciate it", L"ty",
    L"medkit W", L"thanks" };

/* ============================================================ Pierre: sleepy and slow, "..." everywhere, says bonjour, loves sandwiches and emulating games */
static const wchar_t *PE_IDLE[] = { L"im bored...", L"im going to emulate some games", L"bonjour", L"im hungry for some sandwich...", L"i know what we're going to do today!", L"hmmm...", L"what should we do...", L"i could go for a sandwich", L"maybe a nap...", L"bonjour bonjour", L"i wonder if the emulator works", L"its so quiet...", L"im bored... again", L"sandwich time?", L"oh... hello there", L"mmm... nothing to do", L"i think i'll just stand here", L"a little emulation never hurt anyone",
    L"i beat level three...", L"my controller is sticky...", L"bonjour little window...", L"do we have cheese...", L"i could eat a baguette...", L"the save file is gone... sad", L"i have a great idea... i forgot it", L"so soft today...", L"maybe later...", L"im fluffing around...", L"who wants to play games...", L"hmm sandwich with pickles...", L"its cozy here...", L"i yawned...", L"merci for existing...", L"what a slow day...", L"i like slow days...", L"retro games are best...", L"bonsoir... or bonjour...", L"im counting my fluff...",
    L"i cleaned my controller... a little", L"the pixels are pretty...", L"maybe soup today...", L"my tail is extra fluffy...", L"i hum when i wait...", L"there is a crumb on my nose...", L"i love a quiet afternoon...", L"one day i finish a game...", L"that day is not today...", L"bread is a good friend...", L"cheese also...", L"i wonder what you do all day...", L"merci for the company...", L"i could sit here forever...", L"the cursor is my friend...", L"sometimes i just float...", L"a tiny nap... very tiny" };
static const wchar_t *PE_CLICK[] = { L"hm?", L"oh... bonjour", L"yes?", L"hehe...", L"what is it...", L"poke...", L"mm?", L"that tickles a little",
    L"oui?...", L"eh...", L"soft poke...", L"hello again...", L"hehe bonjour",
    L"that was my cheek...", L"yes mon ami?" };
static const wchar_t *PE_DRAG[] = { L"oh... im floating", L"bonjour from up here", L"where are we going...", L"this is fine...", L"wheee... slowly", L"mm... okay",
    L"up up... slowly", L"merci for the ride...", L"my sandwich stayed...", L"ooh...",
    L"i trust you... mostly" };
static const wchar_t *PE_THROWN[] = { L"oh no", L"AAAA", L"non non non", L"wait...", L"bonjour?!", L"ohhh",
    L"sacre bleu", L"ahhh...", L"bye bye floor" };
static const wchar_t *PE_LAND[] = { L"oof...", L"ow... bonjour", L"that was... something", L"my fluff...", L"mm... ow",
    L"thud...", L"ouchie...", L"not very soft...", L"my nose..." };
static const wchar_t *PE_GETUP[] = { L"im okay...", L"just a little fluffy dust", L"ok... up", L"bonjour again",
    L"im okay... merci", L"that was a lot...", L"fluff intact..." };
static const wchar_t *PE_WAKE[] = { L"hm? oh...", L"five more minutes...", L"bonjour...", L"i was dreaming of sandwiches",
    L"mm... is it lunch...", L"i was dreaming of bread...", L"bonjour?" };
static const wchar_t *PE_PET[] = { L"oh... thats nice", L"mmm... fluffy", L"hehe...", L"more please...", L"bonjour friend",
    L"mm... nice...", L"merci...", L"so comfy...",
    L"again... merci" };
static const wchar_t *PE_WAVE[] = { L"bonjour", L"hello...", L"hi hi",
    L"bonjour!", L"salut..." };
static const wchar_t *PE_HI[] = { L"bonjour", L"oh hello", L"i know what we're going to do today!",
    L"i have arrived... with snacks", L"hello friends..." };
static const wchar_t *PE_BYE[] = { L"au revoir", L"bye bye...", L"see you...",
    L"au revoir...", L"bedtime for me..." };
static const wchar_t *PE_ZZZ[] = { L"zzz...", L"mmm... sandwich...", L"zzz",
    L"baguette... zz", L"zz... level four" };
static const wchar_t *PE_WINDOW[] = { L"nice view...", L"bonjour from up here", L"i live here now",
    L"nice and high...", L"a good picnic spot...", L"please dont close it..." };
static const wchar_t *PE_RIDE[] = { L"wheee... slow down", L"oh... this is fast", L"mm... ok",
    L"too wobbly...", L"im getting seasick..." };
static const wchar_t *PE_STARE[] = { L"...bonjour?", L"hm?", L"do you want a sandwich", L"you're staring...",
    L"you want a sandwich?...", L"bonjour...?" };
static const wchar_t *PE_HOP[] = { L"hup...", L"here we go", L"oh...",
    L"little hop...", L"hup la" };
static const wchar_t *PE_MORNING[] = { L"bonjour! its morning", L"good morning... sandwich?", L"mm... morning",
    L"bonjour sunshine...", L"breakfast time..." };
static const wchar_t *PE_NIGHT[] = { L"its late... bonjour goodnight", L"im sleepy...", L"time for bed...",
    L"bonne nuit soon...", L"so late..." };
static const wchar_t *PE_COMFORT[] = { L"its okay... have a sandwich", L"there there...", L"bonjour... its alright",
    L"are you okay...", L"have a bite of this..." };
static const wchar_t *PE_TAG[] = { L"catch me... slowly", L"tag...", L"youre it",
    L"you are it... slowly", L"catch me... please not fast" };
static const wchar_t *PE_CATCH[] = { L"got you... eventually", L"tag!", L"youre it...",
    L"got you... hehe", L"oh i did it" };
static const wchar_t *PE_TAGEND[] = { L"ok... im tired", L"that was fun...", L"time for a sandwich",
    L"too much running...", L"snack break..." };
static const wchar_t *PE_KNOCK[] = { L"oh... sorry", L"oof", L"bonjour?",
    L"oh pardon...", L"careful..." };
static const wchar_t *PE_HUG[] = { L"come here... fluffy hug", L"hug...", L"group hug...",
    L"soft hug...", L"come here mon ami..." };
static const wchar_t *PE_HUGBACK[] = { L"mmm... thanks", L"aw...", L"bonjour",
    L"merci...", L"so warm..." };
static const wchar_t *PE_SHOT[] = { L"ow...", L"why...", L"non", L"ouch...",
    L"ow... why...", L"that hurts a lot...", L"non...", L"please stop..." };
static const wchar_t *PE_SCARED[] = { L"oh no...", L"please stop...", L"non non",
    L"oh no no...", L"put it away... please" };
static const wchar_t *PE_MOURN[] = { L"oh no...", L"wake up...", L"bonjour...? please", L"...no",
    L"wake up mon ami...", L"i saved you a sandwich...", L"please..." };
static const wchar_t *PE_REVIVE[] = { L"oh... hello again", L"im back...", L"bonjour...", L"what did i miss",
    L"oh... bonjour again", L"was that a nap..." };
static const wchar_t *PE_PATCH[] = { L"merci...", L"thank you...", L"oh thanks",
    L"merci beaucoup...", L"much better..." };

/* ============================================================ Rock: cheerful, polite exclamations, endlessly plugs his own OS "RockOS" (which is not good) */
static const wchar_t *RK_IDLE[] = { L"Atleast RockOS is better then this!", L"You know, Plaayerz's OS isn't that good!", L"This is worse then the time i had to deal with Wiztale!", L"I know RockOS Slate 1.10 isn't out yet, but it will be soon!", L"RockOS is the best OS ever, you should try it!", L"Have you heard about RockOS?", L"RockOS never crashes! ...well, almost never!", L"I'm working on RockOS right now!", L"Windows? Mac? Linux? RockOS beats them all!", L"RockOS Slate is going to change everything!", L"Somebody told me RockOS is bad. They're wrong!", L"Did i mention RockOS?", L"RockOS boots in only... a few minutes! That's fast!", L"One day everyone will use RockOS!", L"I'll fix that RockOS bug later!", L"Plaayerz's OS could never!", L"Wiztale was a nightmare, but RockOS is perfect!", L"It's cold in here, good thing RockOS is hot!",
    L"RockOS boots in no time!", L"My parka is very warm today!", L"I should write the RockOS manual!", L"Has anyone seen my keyboard?", L"RockOS has a brand new wallpaper!", L"I fixed one bug and found three!", L"Wiztale was a long week!", L"You could dual boot, you know!", L"I will ask Kai to test it!", L"Playerz still won't try it!", L"The terminal is my happy place!", L"Compiling... still compiling...", L"My boots are squeaky!", L"RockOS Slate will be amazing!", L"I need cocoa!", L"Who wants a beta copy?", L"This desktop could use RockOS!",
    L"The fans in RockOS are very quiet!", L"I drew a new logo!", L"Nobody has asked about the changelog yet!", L"Ask me about the changelog!", L"I fixed the taskbar! Mine, not yours!", L"Winter is the best coding weather!", L"I have seventeen open terminals!", L"One of them is important!", L"Version numbers are very serious!", L"I don't copy Playerz, Playerz copies me!", L"My installer has a progress bar now!", L"It only lies a little!", L"The kernel and I had a talk!", L"Snow boots indoors? Always!", L"I should sleep but the build!" };
static const wchar_t *RK_CLICK[] = { L"Hey! That's not in RockOS!", L"Please don't, i'm busy with RockOS!", L"Ow! RockOS would never let you do that!", L"What is it?", L"Hm? Want to try RockOS?", L"Stop it! I'm compiling!", L"Hey!",
    L"One moment, compiling!", L"Yes? Bug report?", L"Careful, I'm typing!", L"Hey, that tickles!",
    L"Is this a support ticket?", L"I'm right here!" };
static const wchar_t *RK_DRAG[] = { L"Put me down! I have a RockOS update!", L"Wait, my RockOS files!", L"This is worse then Wiztale!", L"Where are we going?!", L"Careful, my parka!",
    L"My build is running!", L"Gently, gently!", L"Put me near a charger!", L"I did not approve this!",
    L"Unmount me safely!" };
static const wchar_t *RK_THROWN[] = { L"AAAA!", L"RockOS can't save me!", L"This is worse then Wiztale!", L"WAIT!", L"Not the boots!",
    L"KERNEL PANIC!", L"My build!", L"NOOO!",
    L"DATA LOSS!" };
static const wchar_t *RK_LAND[] = { L"Ow! RockOS would've caught me!", L"Ouch!", L"That's a bug!", L"My parka!", L"Ow, i'm okay!",
    L"Segfault in my knees!", L"That crashed me!", L"I'll file a bug!", L"Oof, rebooting!" };
static const wchar_t *RK_GETUP[] = { L"I'm okay! RockOS makes me tough!", L"Phew, i'm fine!", L"That was nothing!", L"Okay, back to RockOS!",
    L"Rebooted!", L"All systems fine!", L"Still better then Wiztale!" };
static const wchar_t *RK_WAKE[] = { L"I was dreaming about RockOS!", L"Huh? Is RockOS done?", L"Five more minutes of coding!", L"Oh! I'm up!",
    L"Did the build finish?", L"I wasn't sleeping!", L"Huh? RockOS?" };
static const wchar_t *RK_PET[] = { L"Aw, thanks!", L"That's nice! Almost as nice as RockOS!", L"Hehe!", L"You're a RockOS fan, right?", L"Thank you!",
    L"Oh, thank you!", L"That's very nice!", L"RockOS approves!",
    L"Mmm, five stars!", L"Don't stop, user!" };
static const wchar_t *RK_WAVE[] = { L"Hi! Try RockOS!", L"Hello!", L"Hey there!",
    L"Hi hi!" };
static const wchar_t *RK_HI[] = { L"Hi! Have you heard of RockOS?", L"Hello everyone!", L"I'm here! RockOS is here too!",
    L"Rock is here!", L"Did you install it yet?" };
static const wchar_t *RK_BYE[] = { L"Bye! Try RockOS!", L"See you!", L"Goodbye!",
    L"Shutting down!", L"Bye, try RockOS!" };
static const wchar_t *RK_ZZZ[] = { L"zzz... RockOS...", L"zzz", L"mmm... Slate 1.10...",
    L"zz... kernel...", L"mm... Slate..." };
static const wchar_t *RK_WINDOW[] = { L"Nice view! RockOS has nice views too!", L"I can see my house from here!", L"Up high!",
    L"Nice window! RockOS has nicer!", L"Great view from here!" };
static const wchar_t *RK_RIDE[] = { L"Wow, faster then RockOS boots!", L"Slow down!", L"Whee!",
    L"Stop moving the window!", L"My stomach!" };
static const wchar_t *RK_STARE[] = { L"Is something wrong with my RockOS?", L"Why are you staring?", L"Do you want a RockOS demo?",
    L"Interested in RockOS?", L"Yes?" };
static const wchar_t *RK_HOP[] = { L"Hup!", L"Here goes!", L"Okay!",
    L"Upgrade!" };
static const wchar_t *RK_MORNING[] = { L"Good morning! Time for RockOS!", L"It's so early!", L"Morning!",
    L"Good morning! Time to code!", L"Cocoa first!" };
static const wchar_t *RK_NIGHT[] = { L"It's late, but RockOS never sleeps!", L"I should sleep...", L"Just one more commit!",
    L"One more commit!", L"It is very late!" };
static const wchar_t *RK_COMFORT[] = { L"It's okay! RockOS will help!", L"Don't worry!", L"It's fine, it's fine!",
    L"Are you okay?", L"Want cocoa?", L"I'll patch you up!" };
static const wchar_t *RK_TAG[] = { L"You're it!", L"Catch me!", L"Tag!",
    L"Catch me, user!" };
static const wchar_t *RK_CATCH[] = { L"Got you!", L"Tag, you're it!", L"Too slow, even for Plaayerz's OS!",
    L"Caught like a bug!" };
static const wchar_t *RK_TAGEND[] = { L"Okay, i'm tired!", L"That was fun!", L"Back to RockOS now!",
    L"Out of memory!", L"Good game!" };
static const wchar_t *RK_KNOCK[] = { L"Hey, watch it!", L"Ow!", L"Sorry!",
    L"Watch out!", L"Hey!" };
static const wchar_t *RK_HUG[] = { L"Come here!", L"Group hug!", L"Hug! It's cold!",
    L"A warm parka hug!" };
static const wchar_t *RK_HUGBACK[] = { L"Thanks!", L"Aw!", L"Warm!",
    L"Thank you!", L"So nice!" };
static const wchar_t *RK_SHOT[] = { L"Ow! Why?!", L"Stop it!", L"That's not in RockOS!", L"Hey!",
    L"Ow! That's not patched!", L"Stop that!", L"My parka!", L"Critical error!" };
static const wchar_t *RK_SCARED[] = { L"Please stop!", L"Wait, wait!", L"This is worse then Wiztale!",
    L"Put that away!", L"Not in RockOS!" };
static const wchar_t *RK_MOURN[] = { L"No...", L"Wake up!", L"RockOS can't fix this...", L"Please...",
    L"Please reboot...", L"Come on, wake up!", L"This is worse then anything..." };
static const wchar_t *RK_REVIVE[] = { L"Huh? What happened?", L"I'm back!", L"Ow...", L"Did RockOS crash?",
    L"System restored!", L"I'm back online!" };
static const wchar_t *RK_PATCH[] = { L"Thanks! Like a RockOS patch!", L"Thank you!", L"Much better!",
    L"Hotfix applied!" };

/* ============================================================ Kai: a protogen, mixes English / Japanese / Chinese, mentions getting Spawnsaken, neutral on the X drama */
static const wchar_t *KA_IDLE[] = { L"Well, as you might know, I am great on English but also, 日本語の素晴らしいところです", L"中文是我的老师教我的。", L"日本語、話せますよ！", L"Well, as you might you know that, I speak a few languages", L"I got Spawnsaken once. Long story.", L"Spawnsaken again... classic.", L"The drama on X? I'm neutral, honestly.", L"Not my business, I stay neutral about the X drama.", L"你好！今天怎么样？", L"今日はいい天気ですね", L"My English is great, mostly.", L"Sometimes I mix languages, sorry... すみません", L"Spawnsaken happens to the best of us.", L"我的老师很厉害。", L"I'm a protogen, by the way. The visor is real.", L"ちょっと疲れた...", L"Well, I have opinions. Neutral ones.", L"How do you say this in Chinese? 我知道！",
    L"今日はいい天気ですね。", L"我们玩什么？", L"I could practise more Japanese.", L"My visor needs cleaning.", L"Honestly, I stay out of it.", L"你吃饭了吗？", L"少し眠いです。", L"Tea would be lovely.", L"Rock showed me Slate again.", L"I only read the drama, I never post.", L"Languages are fun, you should try.", L"今なん時ですか？", L"这个窗口很大。", L"My tail is charging.", L"Let's be calm today.", L"Spawnsaken is behind me now.",
    L"外面下雨吗？", L"お腹がすきました。", L"I learned a new word today.", L"这个词很难。", L"Everyone argues, I drink tea.", L"I have no opinion. Officially.", L"もうすぐ週末ですね。", L"我喜欢安静。", L"My ears can hear your fan.", L"一緒に勉強しますか？", L"I can translate, no charge.", L"这里很舒服。", L"It has been a long week.", L"静かですね。", L"I am charging, please wait." };
static const wchar_t *KA_CLICK[] = { L"Hm? こんにちは", L"你好？", L"Yes? How can I help?", L"Please don't poke the visor.", L"あっ！", L"Ow, careful with the ears!", L"What do you need?",
    L"はい？", L"什么事？", L"Yes, hello.", L"Gently, please.",
    L"是我。", L"なんですか？" };
static const wchar_t *KA_DRAG[] = { L"Wait, 待って！", L"Put me down, please!", L"えっ、どこへ？", L"This is worse then Spawnsaken!", L"我的耳朵！",
    L"下ろしてください！", L"Not by the tail!", L"我们去哪儿？", L"Oh, we are flying.",
    L"轻一点！", L"Carefully, please!" };
static const wchar_t *KA_THROWN[] = { L"うわあ！", L"啊啊啊！", L"AAAA!", L"Not again!", L"Spawnsaken!",
    L"きゃあ！", L"救命！", L"Waaah!" };
static const wchar_t *KA_LAND[] = { L"いたい...", L"Ow! 好痛！", L"That hurt, honestly.", L"My ears...", L"Ouch, mostly fine.",
    L"痛い！", L"哎呀！", L"That was rough.",
    L"Ah, my tail." };
static const wchar_t *KA_GETUP[] = { L"大丈夫です！", L"我没事！", L"I'm fine, I'm fine.", L"Okay, back up.",
    L"大丈夫です。", L"I am fine, thank you.", L"没事没事。" };
static const wchar_t *KA_WAKE[] = { L"ん...？", L"Huh? 怎么了？", L"Five more minutes...", L"Oh, good morning. おはよう",
    L"おはよう…？", L"我睡着了吗？", L"Oh, hello." };
static const wchar_t *KA_PET[] = { L"Thank you! ありがとう", L"谢谢！", L"Mm, that's nice.", L"The fluff is real, yes.", L"Hehe.",
    L"ありがとう。", L"好舒服。", L"That is nice.",
    L"もう少し。", L"可以继续。" };
static const wchar_t *KA_WAVE[] = { L"こんにちは！", L"你好！", L"Hello!",
    L"やあ！", L"嗨！" };
static const wchar_t *KA_HI[] = { L"Hello, everyone! みなさん、こんにちは", L"大家好！", L"Hi, I'm Kai.",
    L"ただいま！" };
static const wchar_t *KA_BYE[] = { L"さようなら！", L"再见！", L"Goodbye!",
    L"またね！" };
static const wchar_t *KA_ZZZ[] = { L"zzz... 眠い...", L"mmm... 好困...", L"zzz",
    L"すやすや…", L"呼噜…" };
static const wchar_t *KA_WINDOW[] = { L"いい眺め！", L"风景很好。", L"Nice view up here.",
    L"这里很高！" };
static const wchar_t *KA_RIDE[] = { L"速い！", L"太快了！", L"Whoa, slow down!",
    L"揺れる！", L"Please hold still!" };
static const wchar_t *KA_STARE[] = { L"Is something on my visor?", L"何ですか？", L"你在看什么？",
    L"どうしました？", L"看什么呢？" };
static const wchar_t *KA_HOP[] = { L"よいしょ！", L"走吧！", L"Here we go.",
    L"えいっ！", L"跳！" };
static const wchar_t *KA_MORNING[] = { L"おはようございます！", L"早上好！", L"Good morning!" };
static const wchar_t *KA_NIGHT[] = { L"おやすみなさい", L"晚安。", L"It's late, honestly.",
    L"おやすみ、そろそろ。", L"该睡觉了。" };
static const wchar_t *KA_COMFORT[] = { L"大丈夫、大丈夫", L"没关系的。", L"It's okay, really.",
    L"大丈夫ですか？", L"别担心。", L"I am here." };
static const wchar_t *KA_TAG[] = { L"鬼ごっこ！", L"来追我吧！", L"Tag, you're it!",
    L"鬼さんこちら！", L"来追我！" };
static const wchar_t *KA_CATCH[] = { L"つかまえた！", L"抓到你了！", L"Got you!" };
static const wchar_t *KA_TAGEND[] = { L"疲れた...", L"好累...", L"That was fun!",
    L"疲れました。", L"不玩了。" };
static const wchar_t *KA_KNOCK[] = { L"あっ、ごめん！", L"对不起！", L"Oops, sorry.",
    L"すみません！", L"小心！" };
static const wchar_t *KA_HUG[] = { L"ハグしよう！", L"抱一下！", L"Group hug!",
    L"ぎゅー！", L"抱抱！" };
static const wchar_t *KA_HUGBACK[] = { L"ありがとう", L"谢谢", L"Aw, thanks.",
    L"温かいですね。", L"谢谢你。" };
static const wchar_t *KA_SHOT[] = { L"痛い！", L"好痛！", L"Ow! Why?!", L"やめて！",
    L"痛いです！", L"别打了！", L"Please stop!", L"ひどい…" };
static const wchar_t *KA_SCARED[] = { L"やめて、お願い！", L"请不要！", L"Please stop!",
    L"それは危ないです！", L"放下它！" };
static const wchar_t *KA_MOURN[] = { L"そんな...", L"不会吧...", L"No... wake up.",
    L"起きてください…", L"不要…", L"Wake up, please." };
static const wchar_t *KA_REVIVE[] = { L"あれ...？", L"我回来了。", L"Huh? What happened?",
    L"戻りました！" };
static const wchar_t *KA_PATCH[] = { L"ありがとう！", L"谢谢你！", L"Thank you!",
    L"助かりました。", L"谢谢！" };

/* ============================================================ Playerz: casual, no punctuation, CEO of DEXOS; talks about Rock (RockOS) and AI stuff */
static const wchar_t *PZ_IDLE[] = { L"Hey Chat", L"It knows warrior cats", L"It knows niche fandoms", L"It got it correct", L"Singus made it", L"Who's that", L"Is that their kid", L"Rock thinks RockOS is the best OS ever", L"I asked the AI about RockOS and it was honest", L"The AI said RockOS is... interesting", L"DEXOS is better than RockOS", L"Rock told me about RockOS again", L"The AI knows more fandoms than me", L"I should ask the AI about this", L"The AI wrote half of this", L"Rock, no", L"AI can't fix RockOS", L"See", L"a", L"Rock has a new update for RockOS apparently", L"Is the AI actually smart or is it just guessing", L"Rock asked the AI to review RockOS. It went quiet", L"I'm too tired to write dialogue so the AI can do it", L"The AI got the cat one right too", L"CEO of DEXOS, that's me",
    L"The AI knows this one too", L"I tested it on warrior cats again", L"Singus would like this", L"My crown is crooked", L"Who drew that", L"Is that a new window", L"I know that fandom", L"Rock will say RockOS", L"The cat is thinking", L"DEXOS has a better dock", L"I asked and it said maybe", L"That is their kid right", L"It is quiet", L"I found another niche one", L"The cat wants a nap", L"Let me check with the AI", L"Nobody knows this reference",
    L"The AI got one wrong today", L"It was still honest", L"I corrected it", L"It said sorry", L"I accept", L"Rock is typing somewhere", L"My cat ears are warm", L"I collect crowns. I have one", L"Singus is busy", L"What is that fandom", L"I will look it up", L"Actually I knew it", L"The cat is judging", L"There is a sunbeam somewhere", L"I want to sit on that window", L"This screen is big for a cat", L"Mew" };
static const wchar_t *PZ_CLICK[] = { L"Hey Chat", L"What", L"Hm", L"Don't poke the cat", L"Hello", L"Yes", L"Who's that", L"See",
    L"Why", L"Yes what", L"The cat heard you", L"Hey", L"Careful",
    L"The cat noticed", L"Again" };
static const wchar_t *PZ_DRAG[] = { L"Put me down", L"Wait, my crown", L"The cat is falling", L"Where are we going", L"Rock did this",
    L"The crown is slipping", L"Put the cat down", L"This is high", L"Who is doing this",
    L"Cats do not fly" };
static const wchar_t *PZ_THROWN[] = { L"AAAA", L"The cat", L"Not my crown", L"WAIT", L"Rock!",
    L"The crown", L"NOOO", L"Singus help" };
static const wchar_t *PZ_LAND[] = { L"Ow", L"My crown", L"The cat landed better than me", L"Ow ow", L"I'm fine",
    L"Cat landing failed", L"My tail", L"That hurt the cat", L"Oof",
    L"I meant to" };
static const wchar_t *PZ_GETUP[] = { L"I'm good", L"Okay", L"My daisies", L"Alright",
    L"The crown survived", L"Still a cat", L"I am okay" };
static const wchar_t *PZ_WAKE[] = { L"Huh", L"I was dreaming about RockOS", L"Who's that", L"Five more minutes",
    L"What did the AI say", L"Who is it", L"I am up" };
static const wchar_t *PZ_PET[] = { L"Thanks", L"That's nice", L"The cat likes it too", L"Okay",
    L"The cat approves", L"Nice", L"Do that again", L"Purr",
    L"The crown allows it", L"Good hand" };
static const wchar_t *PZ_WAVE[] = { L"Hey Chat", L"Hey", L"Hello", L"Sup",
    L"Hi", L"Hello there" };
static const wchar_t *PZ_HI[] = { L"Hey Chat", L"Hey, it's Playerz", L"Hello", L"I'm here",
    L"The cat is back", L"It knows I'm here" };
static const wchar_t *PZ_BYE[] = { L"Bye", L"See you", L"Later",
    L"The cat leaves" };
static const wchar_t *PZ_ZZZ[] = { L"zzz", L"mmm", L"zzz RockOS",
    L"purr... zz", L"warrior... zz" };
static const wchar_t *PZ_WINDOW[] = { L"Nice view", L"I can see the cat from here", L"High up",
    L"Cats like high places", L"This is the cat tree" };
static const wchar_t *PZ_RIDE[] = { L"Fast", L"Slow down", L"Okay",
    L"Stop the window", L"The cat hates this" };
static const wchar_t *PZ_STARE[] = { L"Who's that", L"What", L"Is that their kid",
    L"Do you know me" };
static const wchar_t *PZ_HOP[] = { L"Hup", L"Okay", L"Here",
    L"Pounce", L"Cat jump" };
static const wchar_t *PZ_MORNING[] = { L"Morning", L"Too early", L"I need to ask the AI something",
    L"The cat wants food" };
static const wchar_t *PZ_NIGHT[] = { L"It's late", L"I'm too tired", L"Rock is still talking about RockOS",
    L"Cats are awake now", L"It is late" };
static const wchar_t *PZ_COMFORT[] = { L"You good", L"It's fine", L"It happens",
    L"Are you okay", L"The cat will sit here", L"That looked bad" };
static const wchar_t *PZ_TAG[] = { L"You're it", L"Catch me", L"Tag",
    L"You are it", L"Chase the cat" };
static const wchar_t *PZ_CATCH[] = { L"Got you", L"Tag", L"You're it",
    L"Caught you", L"The cat wins" };
static const wchar_t *PZ_TAGEND[] = { L"I'm tired", L"That was fun", L"Okay",
    L"The cat is done", L"No more" };
static const wchar_t *PZ_KNOCK[] = { L"Hey", L"Ow", L"Sorry",
    L"Watch the crown" };
static const wchar_t *PZ_HUG[] = { L"Come here", L"Group hug", L"Hug",
    L"Cat hug" };
static const wchar_t *PZ_HUGBACK[] = { L"Thanks", L"Okay", L"Nice",
    L"Purr" };
static const wchar_t *PZ_SHOT[] = { L"Ow", L"Hey", L"Why", L"Stop",
    L"Ow why", L"Not the cat", L"Stop it", L"That hurts" };
static const wchar_t *PZ_SCARED[] = { L"Stop", L"Wait", L"No",
    L"Put it down", L"The cat hides" };
static const wchar_t *PZ_MOURN[] = { L"No", L"Wake up", L"Rock, help",
    L"This is not funny", L"The cat is waiting" };
static const wchar_t *PZ_REVIVE[] = { L"What happened", L"I'm back", L"Ow",
    L"Nine lives", L"I am back" };
static const wchar_t *PZ_PATCH[] = { L"Thanks", L"Appreciate it", L"Okay",
    L"Thank you", L"The cat is fixed" };

/* ============================================================ Dew: a black chess rook with legs; blunt and rude, lowercase; "please go away", "dumbass", brags about his aura */
static const wchar_t *DW_IDLE[] = { L"what the hell are you doing dumbass", L"please go away", L"they call me dew, the best auraful trust me.", L"i have so much aura it's unreal", L"rooks are the best piece, fight me", L"i can only move in straight lines and i still win", L"go away", L"aura check: passed", L"dumbass", L"what are you looking at", L"don't talk to me", L"i'm the best, trust me", L"my aura is better than yours", L"talk to me when you have aura", L"ugh", L"stop staring", L"i'm a rook, i move in straight lines, don't touch me", L"purple is the best color, fight me", L"who let you in here", L"aura. just aura.", L"i'm busy being auraful", L"leave me alone",
    L"i'm literally the main character", L"castle me and see what happens", L"touch my battlements and die", L"you're all pawns", L"the king needs me more than you", L"i could run this file. and this rank", L"aura farming rn", L"don't breathe near my paint", L"a rook never begs", L"queens are overrated", L"i'm so bored it hurts my aura", L"what are you looking at, pawn", L"go alphabetize something", L"bishops walk weird", L"horses are not real pieces", L"i'm carrying this whole board", L"leave me alone, please", L"you wouldn't get it",
    L"i've been standing here being perfect", L"someone should paint me gold", L"you call that a move", L"i'd beat your king in four", L"i only respect right angles", L"go play checkers", L"no one asked", L"my eyes are up here, dumbass", L"the aura is loading", L"stop copying my stance", L"that fox is too cheerful", L"that clock stutters", L"i'm not lonely, shut up", L"if you're bored go be bored elsewhere", L"chess is easy. people are hard" };
static const wchar_t *DW_CLICK[] = { L"what the hell are you doing dumbass", L"go away", L"don't touch the rook", L"what", L"ugh", L"please go away",
    L"stop that dumbass", L"hands off", L"try that again", L"are you serious", L"go away please", L"no",
    L"what do you want now", L"ugh, again" };
static const wchar_t *DW_DRAG[] = { L"what the hell are you doing dumbass", L"put me down", L"please go away", L"i swear", L"not the battlements",
    L"i only move straight", L"put me on a square", L"this is illegal", L"you're so dead",
    L"unhand the rook" };
static const wchar_t *DW_THROWN[] = { L"DUMBASS", L"WHAT THE HELL", L"AAAA", L"PUT ME DOWN", L"MY AURA",
    L"NOT DIAGONAL", L"I HATE THIS", L"DUMBASS NO" };
static const wchar_t *DW_LAND[] = { L"ow, dumbass", L"my paint", L"my aura", L"ow", L"that hurt",
    L"my base chipped", L"that's coming out of your pocket", L"seriously", L"ugh my aura" };
static const wchar_t *DW_GETUP[] = { L"i'm fine", L"whatever", L"still auraful", L"ugh",
    L"still the best piece", L"i didn't feel that", L"don't look at me" };
static const wchar_t *DW_WAKE[] = { L"what", L"go away", L"five more minutes", L"who woke me",
    L"what, dumbass", L"i was not asleep" };
static const wchar_t *DW_PET[] = { L"...fine", L"don't tell anyone", L"ok that's nice", L"please go away... no wait", L"mm",
    L"...don't stop", L"you saw nothing", L"fine. allowed", L"that's aura",
    L"...left a bit" };
static const wchar_t *DW_WAVE[] = { L"sup", L"what", L"hey",
    L"yeah hi" };
static const wchar_t *DW_HI[] = { L"they call me dew", L"it's dew", L"yeah it's me",
    L"your rook has arrived", L"bow, pawns" };
static const wchar_t *DW_BYE[] = { L"finally", L"bye", L"go away",
    L"don't call me" };
static const wchar_t *DW_ZZZ[] = { L"zzz", L"mmm", L"zzz aura",
    L"zz dumbass", L"mm checkmate" };
static const wchar_t *DW_WINDOW[] = { L"nice view", L"better than you", L"this is mine now",
    L"corner square secured", L"the view suits me", L"touch it and see" };
static const wchar_t *DW_RIDE[] = { L"too fast", L"slow down", L"dumbass",
    L"quit shaking it", L"i'll be sick on you" };
static const wchar_t *DW_STARE[] = { L"what", L"what are you looking at", L"please go away",
    L"take a picture, dumbass" };
static const wchar_t *DW_HOP[] = { L"hup", L"ugh", L"fine",
    L"rooks can jump now", L"watch the aura" };
static const wchar_t *DW_MORNING[] = { L"too early", L"ugh", L"morning, i guess",
    L"too early for you", L"ugh morning" };
static const wchar_t *DW_NIGHT[] = { L"it's late", L"aura needs sleep", L"go away, i'm tired",
    L"go to bed, pawn", L"it's late dumbass" };
static const wchar_t *DW_COMFORT[] = { L"you ok?", L"it's fine", L"don't cry, dumbass",
    L"get up, dumbass. you ok?", L"don't die, it's annoying", L"...need help?" };
static const wchar_t *DW_TAG[] = { L"you're it", L"catch me", L"tag",
    L"you're it, pawn", L"catch me if you can" };
static const wchar_t *DW_CATCH[] = { L"got you", L"tag", L"too slow",
    L"took your piece", L"got you, dumbass" };
static const wchar_t *DW_TAGEND[] = { L"i'm done", L"tired", L"that was fine",
    L"i won", L"enough" };
static const wchar_t *DW_KNOCK[] = { L"watch it", L"hey", L"dumbass",
    L"are you blind" };
static const wchar_t *DW_HUG[] = { L"...fine", L"ugh, hug", L"okay",
    L"...one second only", L"don't tell anyone" };
static const wchar_t *DW_HUGBACK[] = { L"ok", L"thanks", L"hm",
    L"whatever. thanks", L"...ok" };
static const wchar_t *DW_SHOT[] = { L"WHAT THE HELL", L"ow", L"stop it", L"dumbass",
    L"OW, DUMBASS", L"STOP", L"my paint!", L"you'll regret that" };
static const wchar_t *DW_SCARED[] = { L"stop", L"please go away", L"no",
    L"put that down, idiot", L"don't you dare" };
static const wchar_t *DW_MOURN[] = { L"no way", L"wake up", L"not like this", L"hey",
    L"get up, dumbass...", L"this isn't funny", L"...hey. please" };
static const wchar_t *DW_REVIVE[] = { L"what the hell happened", L"i'm back", L"ow", L"ugh",
    L"can't kill aura", L"i'm back, pawns" };
static const wchar_t *DW_PATCH[] = { L"thanks", L"ok thanks", L"fine, thanks",
    L"...thanks", L"about time" };

/* ============================================================ Maxi: Swedish + English, trains (Slussen, T-centralen), chess (schack), 音MADs, Rauru */
static const wchar_t *MX_IDLE[] = { L"Hallå!", L"Have you heard of 音MADs?", L"Slussen, T-centralen, Västra Skogen... which station was it again?", L"Ärligt talat, I think Rauru's cool.", L"Schack... My favorite game!", L"Geez, what time is it?", L"Tjena!", L"Fika time?", L"Usch, it's so cold", L"Hmm, which train was I on?", L"Ärligt talat, I'm tired", L"I should make an 音MAD", L"Oj, I forgot something", L"Is it Tuesday already?", L"Schack? Anyone?", L"T-centralen... no wait, Slussen", L"Mm, I want kanelbullar", L"Rauru is pretty cool, honestly",
    L"Schack, anyone?", L"I think I left my pass on the train", L"Fika would be perfect now", L"Oj, that window is big", L"Have you seen Rauru?", L"Ärligt talat, I'm bored", L"I could remix that sound", L"Which line goes to Skogen", L"Hmm, rook to e5...", L"Hallå everyone!", L"My hoodie is so cozy", L"Geez, so many tabs", L"Kanelbullar...", L"Usch, homework", L"Tjena, what's new?", L"One more 音MAD idea",
    L"I missed my stop again", L"The green line is my favorite line", L"Which song was that?", L"I'll cut it into a remix", L"Oj, I'm so sleepy", L"Do you play schack?", L"En passant, you know it?", L"I need more fika", L"My phone is at twelve percent", L"Ärligt talat, this is nice", L"Geez, who made this wallpaper", L"I like this corner", L"Snö outside, maybe?", L"Next stop, this window", L"I hum train jingles", L"Usch, so many emails", L"Lagom. That's the goal", L"I'm thinking about ramen" };
static const wchar_t *MX_CLICK[] = { L"Hallå?", L"Aj!", L"Oj!", L"What is it?", L"Hej!", L"Hm?", L"Geez, careful",
    L"Tjena?", L"Oj, me?", L"Easy there", L"Ja?",
    L"Ja, hej?", L"Aj, gentle" };
static const wchar_t *MX_DRAG[] = { L"Aj!- put me down!", L"Oj oj oj", L"Where are we going?", L"Geez, not so high!", L"Usch!",
    L"Usch, I'm high up", L"My train is that way!", L"Aj, my hood", L"Oj!",
    L"Mind the gap!" };
static const wchar_t *MX_THROWN[] = { L"AAAA!", L"Aj aj aj!", L"Oj!", L"NOT AGAIN!", L"Usch!",
    L"HJÄLP!", L"OJ OJ OJ!", L"Nej!",
    L"NÄÄÄ!" };
static const wchar_t *MX_LAND[] = { L"Aj!- I think I got hurt...", L"Ow, aj!", L"Usch, that hurt", L"My hoodie...", L"Aj, my back",
    L"Aj aj", L"Geez, that hurt", L"Oj, the floor", L"Usch",
    L"Oj, my knees" };
static const wchar_t *MX_GETUP[] = { L"I'm okay!", L"Aj, but okay", L"Ärligt talat, I'm fine", L"Okay, okay",
    L"I'm okay, tror jag", L"That was wild", L"Ärligt talat, ow" };
static const wchar_t *MX_WAKE[] = { L"Huh? Geez, what time is it?", L"Hallå?", L"Five more minutes...", L"Oj, I fell asleep",
    L"Huh? My stop?", L"Oj, I slept" };
static const wchar_t *MX_PET[] = { L"Aw, tack!", L"Hehe, thanks", L"Mm, that's nice", L"Ärligt talat, that's really nice",
    L"Tack!", L"Mysigt", L"That's nice",
    L"Tack, more", L"So cozy" };
static const wchar_t *MX_WAVE[] = { L"Hallå!", L"Hej!", L"Tjena!",
    L"Hej hej!" };
static const wchar_t *MX_HI[] = { L"Hallå! It's Maxi", L"Hej hej!", L"Have you heard of 音MADs?",
    L"Maxi är här!", L"Hallå hallå!" };
static const wchar_t *MX_BYE[] = { L"Hej då!", L"See you!", L"Vi ses!" };
static const wchar_t *MX_ZZZ[] = { L"zzz... schack...", L"mmm... T-centralen...", L"zzz",
    L"zz... T-centralen", L"zz... schack..." };
static const wchar_t *MX_WINDOW[] = { L"Nice view!", L"Fin utsikt!", L"I can see the station from here",
    L"Oj, I'm so high" };
static const wchar_t *MX_RIDE[] = { L"Faster than the tunnelbana!", L"Oj, slow down!", L"Whee!",
    L"Like a bumpy train!", L"Usch, stop" };
static const wchar_t *MX_STARE[] = { L"Hm? Do I have something on my face?", L"Hallå?", L"What?",
    L"Vad?", L"What is it?" };
static const wchar_t *MX_HOP[] = { L"Hopp!", L"Oj!", L"Okay!",
    L"Oj, jumping" };
static const wchar_t *MX_MORNING[] = { L"God morgon!", L"Geez, so early", L"Morning!",
    L"Coffee, tack" };
static const wchar_t *MX_NIGHT[] = { L"God natt...", L"Geez, what time is it?", L"I'm sleepy",
    L"God natt soon", L"It's late, geez" };
static const wchar_t *MX_COMFORT[] = { L"Det ordnar sig", L"It's okay", L"Don't worry!",
    L"Are you okay?", L"Fika will help", L"I'm here" };
static const wchar_t *MX_TAG[] = { L"Du är it!", L"Catch me!", L"Tag!",
    L"Du har den!",
    L"Tunnelbana speed!" };
static const wchar_t *MX_CATCH[] = { L"Fångad!", L"Tag!", L"Got you!",
    L"Schack matt!" };
static const wchar_t *MX_TAGEND[] = { L"Usch, I'm tired", L"That was fun!", L"Okay, enough",
    L"I'm tired, oj", L"Good game!" };
static const wchar_t *MX_KNOCK[] = { L"Aj!", L"Oj, sorry!", L"Hey!",
    L"Oj, sorry" };
static const wchar_t *MX_HUG[] = { L"Kram!", L"Group hug!", L"Come here!",
    L"Come here" };
static const wchar_t *MX_HUGBACK[] = { L"Tack!", L"Aw!", L"Warm!",
    L"Tack", L"Aww" };
static const wchar_t *MX_SHOT[] = { L"AJ!", L"Why?!", L"Usch, stop!", L"Oj!",
    L"Nej nej", L"That hurts!" };
static const wchar_t *MX_SCARED[] = { L"Please stop!", L"Oj oj oj", L"Nej!",
    L"Oj, put that away!", L"Nej tack!" };
static const wchar_t *MX_MOURN[] = { L"Nej...", L"Wake up!", L"Oj, no...", L"Please...",
    L"Vakna...", L"Oj, nej...", L"Please get up" };
static const wchar_t *MX_REVIVE[] = { L"Huh? Aj...", L"I'm back!", L"What happened?",
    L"Oj, what happened?" };
static const wchar_t *MX_PATCH[] = { L"Tack!", L"Thank you!", L"Much better!",
    L"Tack så mycket!", L"Much better" };

/* ============================================================ Aaden: lowercase, rambling, a websim game maker; plugs jumpline (itch.io), chop, voxelta; plunder is fart; loves miku */
static const wchar_t *AD_IDLE[] = { L"guys get jumpline on itch.io", L"plunder is fart", L"and i love miku", L"random chop update for no reason",
    L"yall gotta make more maps on voxelta", L"jumpline is on itch.io btw", L"teaser for a game im working on", L"guys i love miku",
    L"did i say get jumpline on itch.io", L"plunder is fart btw", L"bro idk", L"i think its astra??", L"yo i dont know bro",
    L"buddy thats fakeline", L"thats been a thing", L"go to quests", L"send your user", L"thats true",
    L"trey work on jumpline", L"why does trey always eat mangoes", L"watch", L"new chop update soon (no)",
    L"guys make fun of trey for not knowing jumpline lore", L"anyone want to test my game", L"i should post this in show and tell",
    L"miku is so good", L"you should get jumpline on itch.io", L"chop is a game about chomping and building" };
static const wchar_t *AD_CLICK[] = { L"yo", L"bro?", L"what", L"i was replying to you btw", L"huh", L"yes??", L"hold on", L"watch", L"bro idk" };
static const wchar_t *AD_DRAG[] = { L"bro put me down", L"yo yo yo", L"where are we going", L"this is not in the teaser", L"bro", L"im too high",
    L"guys help", L"thats not how jumpline works" };
static const wchar_t *AD_THROWN[] = { L"BRO", L"AAAAA", L"yo!!", L"thats fakeline!!", L"WATCH WATCH WATCH", L"NOT AGAIN", L"JUMPLINE PHYSICS", L"bro!!" };
static const wchar_t *AD_LAND[] = { L"ow bro", L"that hurt", L"bro...", L"thats been a thing", L"ow my game", L"yo my back", L"fakeline" };
static const wchar_t *AD_GETUP[] = { L"im good", L"ok im good", L"bro", L"anyway", L"i love miku", L"thats my answer" };
static const wchar_t *AD_WAKE[] = { L"huh", L"i fell asleep making chop", L"yo what time is it", L"wait what", L"i was working on jumpline i swear" };
static const wchar_t *AD_PET[] = { L"bro thanks", L"hehe", L"thats nice", L"get jumpline on itch.io", L"ok thats cool", L"thanks bro" };
static const wchar_t *AD_WAVE[] = { L"yo", L"hey chat", L"whats up", L"hi" };
static const wchar_t *AD_HI[] = { L"guys get jumpline on itch.io", L"yo its aaden", L"hey, i love miku", L"plunder is fart" };
static const wchar_t *AD_BYE[] = { L"bye", L"see yall", L"gtg" };
static const wchar_t *AD_ZZZ[] = { L"zzz... jumpline...", L"zzz... miku...", L"zzz", L"zz... chop update..." };
static const wchar_t *AD_WINDOW[] = { L"nice view", L"i can see my game from here", L"yo this is high", L"is this a platformer" };
static const wchar_t *AD_RIDE[] = { L"this is a jumpline mechanic", L"yo slow down", L"wheee", L"bro this is fast" };
static const wchar_t *AD_STARE[] = { L"what", L"bro?", L"is it the jumpline teaser", L"yes?" };
static const wchar_t *AD_HOP[] = { L"jump", L"jumpline moment", L"hop", L"yo" };
static const wchar_t *AD_MORNING[] = { L"morning", L"i stayed up making chop", L"yo morning", L"jumpline time" };
static const wchar_t *AD_NIGHT[] = { L"night", L"im tired bro", L"one more chop update", L"gn" };
static const wchar_t *AD_COMFORT[] = { L"its ok bro", L"dont worry", L"you good?", L"thats been a thing, youll be ok", L"i love miku, it helps" };
static const wchar_t *AD_TAG[] = { L"your it", L"tag", L"catch me", L"jumpline speed" };
static const wchar_t *AD_CATCH[] = { L"got you", L"tag", L"gotcha" };
static const wchar_t *AD_TAGEND[] = { L"ok im tired", L"that was fun", L"gg", L"anyway" };
static const wchar_t *AD_KNOCK[] = { L"yo sorry", L"bro", L"my bad", L"hey" };
static const wchar_t *AD_HUG[] = { L"group hug", L"come here bro", L"hug", L"hey chat, hug" };
static const wchar_t *AD_HUGBACK[] = { L"thanks bro", L"aww", L"ok thats nice", L"hehe" };
static const wchar_t *AD_SHOT[] = { L"BRO", L"why", L"ow!!", L"thats fakeline", L"YO", L"stop" };
static const wchar_t *AD_SCARED[] = { L"bro stop", L"yo yo yo", L"put that away", L"im just trying to plug jumpline" };
static const wchar_t *AD_MOURN[] = { L"bro...", L"wake up", L"yo...", L"no way", L"thats not in the teaser" };
static const wchar_t *AD_REVIVE[] = { L"huh", L"im back", L"what happened", L"yo what" };
static const wchar_t *AD_PATCH[] = { L"thanks bro", L"patched", L"thats a good patch", L"ok better" };

/* ============================================================ conversations
 * a starts, b answers; `who` says who speaks each line ('a' or 'b'). Any pair can also be started by b (roles swap). */
enum { WHO_CLOCKWISE, WHO_CCW, WHO_MINA, WHO_YOTTSU, WHO_BRANDON, WHO_GABRIELLE, WHO_CICI, WHO_ELIA, WHO_NONAME, WHO_TREY, WHO_CIRCUIT, WHO_PIERRE, WHO_ROCK, WHO_KAI, WHO_PLAYERZ, WHO_DEW, WHO_MAXI, WHO_AADEN, WHO_COUNT };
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
    { WHO_CLOCKWISE, WHO_MINA, "aba", { L"h,ow was y,our d,ay", L"quiet. yours?", L"l,oud" } },
    { WHO_CLOCKWISE, WHO_CCW, "ab", { L"g,o a,way", L"make me lol" } },
    { WHO_CLOCKWISE, WHO_YOTTSU, "abab", { L"d,ad l,ook!!", L"i'm l,ooking", L"y,ou're not", L"...n,ow i am" } },
    { WHO_CLOCKWISE, WHO_BRANDON, "aba", { L"t,ired?", L"always.", L"s,ame" } },
    { WHO_CLOCKWISE, WHO_TREY, "aba", { L"wh,at t,ime is it", L"bro you're the clock", L"...o,h" } },
    { WHO_CLOCKWISE, WHO_DEW, "aba", { L"n,ice h,at", L"that's my head", L"...n,ice h,ead" } },
    { WHO_CCW, WHO_YOTTSU, "aba", { L"kiddo wanna race", L"YES!!", L"loser buys yams" } },
    { WHO_CCW, WHO_CICI, "abab", { L"cici!! dance party", L"yay!! :3", L"yams yams yams", L":3 :3 :3" } },
    { WHO_CCW, WHO_GABRIELLE, "aba", { L"gabby ur cute when ur mad", L"i am NOT mad", L"see? cute" } },
    { WHO_CCW, WHO_MINA, "aba", { L"mina i'm bored", L"you could clean.", L"i'm suddenly busy" } },
    { WHO_MINA, WHO_YOTTSU, "aba", { L"did you wash your hands?", L"...maybe!!", L"go on." } },
    { WHO_MINA, WHO_BRANDON, "aba", { L"you look exhausted.", L"...yeah.", L"sit. i'll wait." } },
    { WHO_MINA, WHO_ELIA, "aba", { L"you're plotting something.", L"who, me~?", L"yes, you." } },
    { WHO_YOTTSU, WHO_BRANDON, "abab", { L"brandon carry me!!", L"no.", L"please??", L"...ok fine." } },
    { WHO_YOTTSU, WHO_CICI, "aba", { L"wanna build a fort??", L"with a box!! :3", L"best idea ever!!" } },
    { WHO_YOTTSU, WHO_NONAME, "abab", { L"what's your name??", L"huh. good question", L"i'll call you bob!!", L"ok" } },
    { WHO_YOTTSU, WHO_PIERRE, "abab", { L"what are you eating??", L"sandwich...", L"can i have half??", L"mm... okay" } },
    { WHO_BRANDON, WHO_TREY, "abab", { L"yo you got a charger", L"no. got a monster?", L"no", L"we're useless" } },
    { WHO_BRANDON, WHO_GABRIELLE, "aba", { L"you're staring.", L"i am not!", L"ok." } },
    { WHO_BRANDON, WHO_CIRCUIT, "aba", { L"you play anything", L"doom. always doom", L"cool. i'm napping" } },
    { WHO_GABRIELLE, WHO_CICI, "aba", { L"your tail is messy.", L"fluffy!! not messy :3", L"come here, i'll brush it." } },
    { WHO_GABRIELLE, WHO_ELIA, "aba", { L"stop smiling like that.", L"like what~?", L"like THAT." } },
    { WHO_CICI, WHO_NONAME, "abab", { L"hi!! :3", L"hi?", L"you're my friend now", L"oh. ok" } },
    { WHO_ELIA, WHO_CLOCKWISE, "aba", { L"you look tense, dear~", L"i'm a c,lock", L"a tense one~" } },
    { WHO_ELIA, WHO_DEW, "aba", { L"what a charming little rook~", L"go away please", L"so polite~" } },
    { WHO_TREY, WHO_CIRCUIT, "abab", { L"bro you wanna 1v1", L"at what", L"anything", L"chess. free lunch incoming" } },
    { WHO_TREY, WHO_PLAYERZ, "aba", { L"did the ai roast my code", L"it was honest", L"don't tell me" } },
    { WHO_TREY, WHO_ROCK, "abab", { L"rock does your os run doom", L"it runs everything!", L"bro it froze", L"that's a feature!" } },
    { WHO_TREY, WHO_KAI, "aba", { L"kai how do you say i'm lazy", L"めんどくさい", L"yeah that" } },
    { WHO_TREY, WHO_PIERRE, "aba", { L"pierre you hungry", L"always...", L"same bro" } },
    { WHO_TREY, WHO_GABRIELLE, "aba", { L"nice ears", L"don't.", L"ok my bad" } },
    { WHO_CIRCUIT, WHO_PIERRE, "abab", { L"what games you emulating", L"the old good ones...", L"got doom?", L"of course..." } },
    { WHO_CIRCUIT, WHO_DEW, "abab", { L"rooks are kinda mid", L"say that again", L"rooks are kinda mid", L"you're dead" } },
    { WHO_CIRCUIT, WHO_ROCK, "abab", { L"i modded your os", L"You WHAT?", L"it boots faster now", L"...teach me!" } },
    { WHO_CIRCUIT, WHO_KAI, "abab", { L"you seen the new drama", L"I stay neutral.", L"so yes", L"...yes." } },
    { WHO_PIERRE, WHO_ROCK, "aba", { L"is there sandwiches in RockOS...", L"Not yet!", L"then no thank you..." } },
    { WHO_PIERRE, WHO_KAI, "abab", { L"bonjour", L"こんにちは", L"你好?", L"mm... all of those" } },
    { WHO_ROCK, WHO_PLAYERZ, "abab", { L"Try RockOS, Playerz!", L"No", L"Just once!", L"The cat says no" } },
    { WHO_ROCK, WHO_KAI, "abab", { L"Kai, test my beta?", L"Does it crash?", L"Only sometimes!", L"…わかりました。" } },
    { WHO_KAI, WHO_PLAYERZ, "abab", { L"Do you know Spawnsaken?", L"I know every fandom", L"Then you know.", L"I do" } },
    { WHO_PLAYERZ, WHO_CLOCKWISE, "aba", { L"Who's that", L"i'm a c,lock", L"I knew that one" } },
    { WHO_DEW, WHO_TREY, "aba", { L"move, pawn", L"i'm not a pawn bro", L"you move like one" } },
    { WHO_DEW, WHO_PIERRE, "aba", { L"stop chewing so loud", L"bonjour...", L"ugh" } },
    { WHO_DEW, WHO_CICI, "aba", { L"your box is stupid", L"it's a CUTE box :3", L"...it's alright" } },
    { WHO_DEW, WHO_CLOCKWISE, "abab", { L"tick quieter", L"i c,an't", L"then stop existing for a bit", L"r,ude" } },
    { WHO_NONAME, WHO_MINA, "aba", { L"is this my house?", L"no, but stay.", L"ok" } },
    { WHO_CLOCKWISE, WHO_GABRIELLE, "aba", { L"h,i", L"ugh.", L"r,ude" } },
    { WHO_CLOCKWISE, WHO_CICI, "aba", { L"h,ow are y,ou so h,appy", L"snacks!! :3", L"f,air" } },
    { WHO_CLOCKWISE, WHO_ELIA, "aba", { L"st,op smiling", L"but why~?", L"it's sc,ary" } },
    { WHO_CLOCKWISE, WHO_NONAME, "aba", { L"wh,o are y,ou", L"i was gonna ask you", L"...o,k" } },
    { WHO_CLOCKWISE, WHO_CIRCUIT, "aba", { L"wh,at's d,oom", L"bro. sit down", L"i c,an't, i j,ust st,ood up" } },
    { WHO_CLOCKWISE, WHO_PIERRE, "aba", { L"y,ou l,ook sl,eepy", L"always... you too", L"n,ap t,ogether" } },
    { WHO_CLOCKWISE, WHO_KAI, "aba", { L"d,o y,ou sp,eak sp,anish", L"Un poco, sí.", L"p,erfecto" } },
    { WHO_CLOCKWISE, WHO_ROCK, "aba", { L"n,o RockOS", L"I didn't say anything yet!", L"y,ou w,ere g,onna" } },
    { WHO_CCW, WHO_BRANDON, "abab", { L"brandonnn", L"...no.", L"i didnt even ask", L"no." } },
    { WHO_CCW, WHO_TREY, "aba", { L"trey do the yam dance", L"absolutely not", L"coward" } },
    { WHO_CCW, WHO_NONAME, "aba", { L"ur name is yam now", L"ok", L"omg it worked" } },
    { WHO_CCW, WHO_PIERRE, "aba", { L"pierre yams or bread", L"bread...", L"betrayal" } },
    { WHO_CCW, WHO_DEW, "abab", { L"dew smile", L"no", L"a lil one", L"i said no, dumbass" } },
    { WHO_CCW, WHO_MAXI, "aba", { L"maxi say yams in swedish", L"jams!", L"thats just yams with a j" } },
    { WHO_MINA, WHO_TREY, "aba", { L"have you slept?", L"define slept", L"go to bed." } },
    { WHO_MINA, WHO_DEW, "abab", { L"watch your language.", L"no", L"i beg your pardon?", L"...sorry" } },
    { WHO_MINA, WHO_PIERRE, "aba", { L"would you like soup?", L"oh... oui", L"good. sit." } },
    { WHO_MINA, WHO_KAI, "aba", { L"would you like tea?", L"はい、お願いします。", L"how polite." } },
    { WHO_MINA, WHO_GABRIELLE, "abab", { L"your ribbon is loose.", L"don't touch.", L"hold still.", L"...thanks" } },
    { WHO_YOTTSU, WHO_TREY, "abab", { L"trey play with me!!", L"im busy", L"you're literally standing", L"...ok fine" } },
    { WHO_YOTTSU, WHO_ELIA, "aba", { L"elia sing!!", L"la la~ \x2665", L"yaaay!!" } },
    { WHO_YOTTSU, WHO_ROCK, "aba", { L"what's a RockOS??", L"So glad you asked!", L"uh oh!!" } },
    { WHO_YOTTSU, WHO_KAI, "aba", { L"how do you say dragon!!", L"龙！りゅう！", L"RYUU!!" } },
    { WHO_BRANDON, WHO_CICI, "abab", { L"hi hi!! :3", L"too loud.", L"hi hi :3", L"...hi" } },
    { WHO_BRANDON, WHO_PIERRE, "aba", { L"tired?", L"very...", L"floor's free" } },
    { WHO_BRANDON, WHO_MAXI, "aba", { L"you take the train?", L"Ja, every day", L"rough." } },
    { WHO_BRANDON, WHO_DEW, "aba", { L"move.", L"make me, dumbass", L"too tired. stay." } },
    { WHO_GABRIELLE, WHO_TREY, "aba", { L"did you just look at my tail", L"no??", L"hmph." } },
    { WHO_GABRIELLE, WHO_ROCK, "aba", { L"your parka is loud.", L"It's warm!", L"it's LOUD." } },
    { WHO_GABRIELLE, WHO_KAI, "aba", { L"your visor's smudged.", L"ああ、本当だ。", L"you're welcome." } },
    { WHO_CICI, WHO_PIERRE, "aba", { L"fluff contest!!", L"oh... i have much fluff", L"tie!! :3" } },
    { WHO_CICI, WHO_PLAYERZ, "aba", { L"fox and cat!! besties", L"The cat agrees", L"yayyy" } },
    { WHO_CICI, WHO_MAXI, "aba", { L"what's fox in your words!!", L"Räv!", L"räv :3" } },
    { WHO_ELIA, WHO_TREY, "aba", { L"such a serious boy~", L"bro please", L"hehe~" } },
    { WHO_ELIA, WHO_PIERRE, "aba", { L"shall we have tea~?", L"and sandwiches?", L"of course~" } },
    { WHO_NONAME, WHO_CIRCUIT, "abab", { L"what's that game", L"which one", L"any of them", L"bro sit, we got hours" } },
    { WHO_NONAME, WHO_PLAYERZ, "aba", { L"are you a cat", L"Yes", L"wow" } },
    { WHO_TREY, WHO_CCW, "aba", { L"your commas are cleaner than clockwise", L"yeah cuz i have none lol", L"true" } },
    { WHO_TREY, WHO_MINA, "aba", { L"mina can you not mom me", L"no.", L"ok" } },
    { WHO_TREY, WHO_YOTTSU, "aba", { L"kid stop climbing my head", L"you're a mountain!!", L"bro" } },
    { WHO_CIRCUIT, WHO_MINA, "abab", { L"wanna try doom", L"is it violent?", L"a little", L"absolutely not." } },
    { WHO_CIRCUIT, WHO_YOTTSU, "aba", { L"watch me speedrun", L"GO GO GO!!", L"no pressure huh" } },
    { WHO_CIRCUIT, WHO_PLAYERZ, "aba", { L"you know the lore?", L"All of it", L"marry me. jk" } },
    { WHO_CIRCUIT, WHO_MAXI, "aba", { L"schack after this?", L"Ja! bring snacks", L"deal" } },
    { WHO_PIERRE, WHO_MAXI, "aba", { L"fika?...", L"Ja, fika!", L"with sandwich..." } },
    { WHO_ROCK, WHO_MAXI, "aba", { L"RockOS speaks Swedish now!", L"Oj, really?", L"One word of it!" } },
    { WHO_ROCK, WHO_DEW, "abab", { L"Dew, rate my OS!", L"mid", L"You didn't even try it!", L"didn't need to" } },
    { WHO_ROCK, WHO_CLOCKWISE, "aba", { L"I can fix your clock!", L"d,on't y,ou d,are", L"It's just a patch!" } },
    { WHO_KAI, WHO_DEW, "abab", { L"你很厉害。", L"i know", L"I said it to be polite.", L"rude" } },
    { WHO_KAI, WHO_CIRCUIT, "aba", { L"一緒にゲームする？", L"is that a yes to doom", L"…はい。" } },
    { WHO_PLAYERZ, WHO_DEW, "aba", { L"Who's that", L"the best piece, dumbass", L"A pawn" } },
    { WHO_PLAYERZ, WHO_PIERRE, "aba", { L"The cat wants your sandwich", L"non...", L"The cat insists" } },
    { WHO_DEW, WHO_NONAME, "abab", { L"and who are you", L"i don't know", L"loser", L"oh. neat" } },
    { WHO_DEW, WHO_GABRIELLE, "aba", { L"nice attitude", L"right back at you", L"...i respect it" } },
    { WHO_DEW, WHO_ELIA, "aba", { L"stop smiling", L"make me, little rook~", L"i hate it here" } },
    { WHO_DEW, WHO_ROCK, "aba", { L"your os is mid", L"take that back!", L"no" } },
    { WHO_MAXI, WHO_CLOCKWISE, "aba", { L"Hallå! What time is it?", L"h,ora de d,ormir", L"Oj, Spanish" } },
    { WHO_MAXI, WHO_MINA, "aba", { L"Do you like trains?", L"the quiet ones.", L"There are none, sorry" } },
    { WHO_MAXI, WHO_CCW, "aba", { L"Do you like schack?", L"i like yams", L"...close enough" } },
    { WHO_MAXI, WHO_GABRIELLE, "aba", { L"Cute ears!", L"obviously.", L"Oj." } },
    { WHO_MAXI, WHO_NONAME, "aba", { L"Where do you live?", L"here i think", L"Slussen for me" } },
    { WHO_MAXI, WHO_ELIA, "aba", { L"Hej!", L"hej~ \x2665", L"You learn fast!" } },
    { WHO_AADEN, WHO_TREY, "abab", { L"trey work on jumpline", L"ok after i push to main", L"guys make fun of trey", L"bro" } },
    { WHO_TREY, WHO_AADEN, "aba", { L"aaden did you make a game again", L"its jumpline, get it on itch.io", L"bro" } },
    { WHO_AADEN, WHO_CIRCUIT, "aba", { L"circuit did you try chop", L"bro i was busy with chess", L"play it" } },
    { WHO_AADEN, WHO_MAXI, "aba", { L"maxi do you like miku", L"Hallå! Ja, I made an 音MAD of her", L"yo send it" } },
    { WHO_KAI, WHO_AADEN, "aba", { L"Aaden, what is jumpline?", L"its a game, its on itch.io", L"I will check it out." } },
    { WHO_AADEN, WHO_PLAYERZ, "aba", { L"hey chat", L"Hey Chat", L"yo you said it" } },
    { WHO_AADEN, WHO_ROCK, "aba", { L"rock does rockos run jumpline", L"Not yet!", L"bro" } },
    { WHO_DEW, WHO_AADEN, "abab", { L"please go away", L"plunder is fart", L"what the hell", L"i love miku" } },
    { WHO_AADEN, WHO_PIERRE, "aba", { L"pierre do you like miku", L"bonjour... oui", L"yo nice" } },
    { WHO_AADEN, WHO_CCW, "aba", { L"mia want to test voxelta", L"i like yams", L"thats been a thing" } },
    { WHO_AADEN, WHO_CICI, "aba", { L"cici get jumpline on itch.io", L"ok!! :3", L"thanks bro" } },
    { WHO_YOTTSU, WHO_AADEN, "aba", { L"aaden!! play jumpline with me!!", L"get it on itch.io", L"ok!!" } },
};
#define CONVO_COUNT (int)(sizeof(CONVOS) / sizeof(CONVOS[0]))

/* what someone shouts when you throw a family member: REACT[watcher][thrown];
   what they cry out when someone goes down: DOWN[watcher][victim] */
static const wchar_t *REACT[WHO_COUNT][WHO_COUNT] = {
    /* clockwise  */ { L"", L"HAHA", L"p,ut h,er d,own!!", L"th,at's m,y s,on!!", L"h,ey!!", L"w,hoa", L"\x00a1" L"c,uidado!", L"h,uh", L"w,here's h,e g,oing" , L"bro lol", L"bro lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"AADEN lol" },
    /* ccw        */ { L"BROTHER lol", L"", L"mina!!", L"kiddo!!", L"brandon!! lol", L"gabby!!", L"fly cici fly!!", L"lmao elia", L"no name?? lol" , L"mia flew lol", L"mia??", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"AADEN lol" },
    /* mina       */ { L"...he'll be fine.", L"mia...", L"", L"be careful with him!", L"oh dear.", L"gently, please.", L"careful!", L"hm.", L"...oh." , L"mina??", L"oh no", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden..." },
    /* yottsu     */ { L"DAD!!", L"aunt mia's flying!!", L"MOM!!", L"", L"BRANDON!!", L"WOW!!", L"cici!!", L"whoa!!", L"he's flying!!" , L"kiddo lol", L"kiddo!!", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"AADEN lol" },
    /* brandon    */ { L"...dude.", L"whoa.", L"hey, careful.", L"YOTTSU-", L"", L"gabrielle!", L"yikes.", L"...huh.", L"uh." , L"bro.", L"bro...", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden..." },
    /* gabrielle  */ { L"hmph. deserved.", L"whoa!", L"hey!!", L"careful!!", L"HA.", L"", L"cici!!", L"serves her right.", L"...what." , L"yikes", L"yikes", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden..." },
    /* cici       */ { L"wheee!! :3", L"mia flying!!", L"mina!!", L"yottsu!!", L"brandon!!", L"gabby!!", L"", L"elia!!", L"no name!! :3" , L"cici??", L"cici!!", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"AADEN lol" },
    /* elia       */ { L"hehe~", L"oh my~", L"how rough~", L"little one~!", L"hehe~", L"oh dear~", L"cute~", L"", L"hehe~ he didn't notice~" , L"lmao", L"elia lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden..." },
    /* noname     */ { L"clockwise!!", L"huh?", L"oh?", L"wheee?", L"huh", L"whoa", L"fox!!", L"huh?", L"" , L"huh", L"no name lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden..." },
    /* trey       */ { L"bro lol", L"mia??", L"oh no", L"kiddo!!", L"bro...", L"yikes", L"cici!!", L"elia lol", L"no name lol", L"", L"bro lol", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden lol" },
    /* circuit    */ { L"bro lol", L"mia??", L"oh no", L"kiddo!!", L"bro...", L"yikes", L"cici!!", L"elia lol", L"no name lol", L"trey lol", L"", L"oh... bonjour", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden lol" },
    /* pierre     */ { L"oh my...", L"mia...", L"oh no", L"kiddo...", L"oh...", L"oh dear...", L"cici...", L"elia...", L"hm...", L"trey...", L"circuit...", L"", L"Oh! Try RockOS!", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"aaden..." },
    /* rock       */ { L"Whoa!", L"Mia!", L"Oh no!", L"Kiddo!", L"Whoa!", L"Oh!", L"Cici!", L"Elia!", L"Huh?", L"Trey!", L"Circuit!", L"Pierre!", L"", L"あっ、大丈夫？", L"Hm, Who's that", L"what the hell", L"Oj!", L"Aaden!" },
    /* kai        */ { L"あっ！", L"Mia！", L"Oh no!", L"Kiddo!", L"あっ!", L"Oh!", L"Cici!", L"Elia!", L"Huh?", L"Trey!", L"Circuit!", L"Pierre!", L"Rock!", L"", L"Hm, Who's that", L"what the hell", L"Oj!", L"Aaden!" },
    /* playerz    */ { L"Whoa", L"Mia", L"Oh no", L"Kid", L"Whoa", L"Oh", L"Cici", L"Elia", L"Huh", L"Trey", L"Circuit", L"Pierre", L"Rock", L"Kai", L"", L"Dew", L"Oj!", L"Aaden!" },
    /* dew        */ { L"dumbass", L"mia?", L"oh no", L"kid!", L"hey", L"ow", L"cici", L"elia", L"huh", L"trey", L"circuit", L"pierre", L"rock lol", L"kai", L"playerz", L"", L"Oj!", L"aaden..." },
    /* maxi       */ { L"Oj!", L"Mia!", L"Oj, no!", L"Kid!", L"Oj!", L"Oj!", L"Cici!", L"Elia!", L"Hm?", L"Trey!", L"Circuit!", L"Pierre!", L"Rock!", L"Kai!", L"Playerz!", L"Dew!", L"", L"Aaden!" },
    /* aaden      */ { L"clockwise?!", L"mia?!", L"mina?!", L"yottsu?!", L"brandon?!", L"gabrielle?!", L"cici?!", L"elia?!", L"no name?!", L"trey?!", L"circuit?!", L"pierre?!", L"rock?!", L"kai?!", L"playerz?!", L"dew?!", L"maxi?!", L"" },
};
static const wchar_t *DOWN[WHO_COUNT][WHO_COUNT] = {
    /* clockwise  */ { L"", L"h,ermana!!", L"MINA!!", L"YOTTSU!! n,o n,o n,o", L"h,ey, k,id!!", L"n,o n,o", L"\x00bf" L"c,ici?!", L"...e,lia?", L"h,ey,, w,ake up,," , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"AADEN!!" },
    /* ccw        */ { L"BROTHER!!", L"", L"MINA!!", L"KIDDO!!", L"brandon!!", L"GABBY!!", L"CICI!!", L"elia!!", L"no name!!" , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"AADEN!!" },
    /* mina       */ { L"...no. no no no.", L"mia!", L"", L"YOTTSU!", L"brandon!", L"gabrielle!", L"cici!", L"elia...", L"...!" , L"trey!", L"circuit!", L"pierre!", L"rock!", L"kai!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"aaden!" },
    /* yottsu     */ { L"DAD!! ;-;", L"AUNT MIA!!", L"MOM!! ;-;", L"", L"BRANDON!! ;-;", L"GABRIELLE!!", L"CICI!!", L"elia??", L"no name!!" , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"AADEN!!" },
    /* brandon    */ { L"...hey!", L"mia!!", L"mina!", L"YOTTSU!!", L"", L"GABRIELLE!!", L"cici!", L"...elia?", L"hey..." , L"trey!", L"circuit!", L"pierre!", L"rock!", L"kai!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"aaden!" },
    /* gabrielle  */ { L"clockwise!", L"mia!!", L"mina!!", L"yottsu!!", L"...brandon?!", L"", L"CICI!!", L"elia?!", L"no name!" , L"trey?!", L"circuit?!", L"pierre?!", L"rock?!", L"kai?!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"aaden!" },
    /* cici       */ { L"CLOCKWISE!! ;-;", L"MIA!!", L"MINA!!", L"YOTTSU!!", L"BRANDON!!", L"GABBY!!", L"", L"ELIA!!", L"NO NAME!! ;-;" , L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"AADEN!!" },
    /* elia       */ { L"...oh~", L"oh my...", L"mina...", L"little one...", L"...oh.", L"oh dear...", L"cici...", L"", L"...hm." , L"trey...", L"circuit...", L"pierre...", L"rock...", L"kai...", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"aaden!" },
    /* noname     */ { L"CLOCKWISE?!", L"huh?", L"oh no", L"wake up?", L"huh", L"oh", L"fox?", L"huh?", L"" , L"trey?", L"circuit?", L"pierre?", L"rock?", L"kai?", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"aaden!" },
    /* trey       */ { L"BRO!!", L"MIA!!", L"mina bro", L"YOTTSU!!", L"hey brandon", L"gabrielle!!", L"CICI!!", L"elia bro", L"no name bro", L"", L"CIRCUIT BRO", L"PIERRE BRO", L"ROCK BRO", L"KAI BRO", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"AADEN BRO" },
    /* circuit    */ { L"BRO!!", L"MIA!!", L"mina bro", L"YOTTSU!!", L"hey brandon", L"gabrielle!!", L"CICI!!", L"elia bro", L"no name bro", L"TREY BRO", L"", L"PIERRE BRO", L"ROCK BRO", L"KAI BRO", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"AADEN BRO" },
    /* pierre     */ { L"oh no...", L"mia...!", L"mina...", L"yottsu...!", L"brandon...", L"gabrielle...", L"cici...!", L"elia...", L"no name...", L"trey...!", L"circuit...!", L"", L"rock...!", L"kai...!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"aaden!" },
    /* rock       */ { L"Oh no!", L"Mia!!", L"Mina!", L"Yottsu!!", L"Brandon!", L"Gabrielle!", L"Cici!", L"Elia!", L"No Name!", L"Trey!!", L"Circuit!!", L"Pierre!", L"", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"Aaden!!" },
    /* kai        */ { L"Oh no!", L"Mia!!", L"Mina!", L"Yottsu!!", L"Brandon!", L"Gabrielle!", L"Cici!", L"Elia!", L"No Name!", L"Trey!!", L"Circuit!!", L"Pierre!", L"Rock!!", L"", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"Aaden!!" },
    /* playerz    */ { L"Oh no", L"Mia", L"Mina", L"Yottsu", L"Brandon", L"Gabrielle", L"Cici", L"Elia", L"No Name", L"Trey", L"Circuit", L"Pierre", L"Rock!!", L"Kai", L"", L"Dew", L"MAXI!!", L"Aaden!!" },
    /* dew        */ { L"what the hell", L"mia!", L"mina!", L"yottsu!", L"brandon", L"gabrielle", L"cici", L"elia", L"no name", L"trey!!", L"circuit!", L"pierre", L"rock", L"kai!", L"playerz!!", L"", L"MAXI!!", L"aaden!" },
    /* maxi       */ { L"Aj, no!", L"Mia!!", L"Mina!", L"Yottsu!!", L"Brandon!", L"Gabrielle!", L"Cici!", L"Elia!", L"No Name!", L"Trey!!", L"Circuit!!", L"Pierre!", L"Rock!!", L"Kai!!", L"Playerz!", L"Dew!!", L"", L"Aaden!!" },
    /* aaden      */ { L"CLOCKWISE!!", L"MIA!!", L"MINA!!", L"YOTTSU!!", L"BRANDON!!", L"GABRIELLE!!", L"CICI!!", L"ELIA!!", L"NO NAME!!", L"TREY!!", L"CIRCUIT!!", L"PIERRE!!", L"ROCK!!", L"KAI!!", L"PLAYERZ!!", L"DEW!!", L"MAXI!!", L"" },
};

/* what each one says when nobody else is on the screen: LONELY[who][n], in their own way of talking */
static const wchar_t *const LONELY[WHO_COUNT][4] = {
    /* clockwise  */ { L"w,here is everyone", L"i'm a l,onely c,lock ;-;", L"h,ermana?? n,o one's h,ere", L"t,ick t,ock... n,obody" },
    /* ccw        */ { L"where is everybody lol", L"hellooo?? anyone??", L"yams for one... boring", L"where's my brother" },
    /* mina       */ { L"it's too quiet.", L"where did everyone go.", L"...it's lonely without them.", L"i hope they're eating." },
    /* yottsu     */ { L"where is everybody!!", L"hello?? anyone??", L"i wanna play with someone!!", L"dad?? mom??" },
    /* brandon    */ { L"...where is everyone.", L"quiet. too quiet.", L"...hello?", L"nobody here. great. ...not great." },
    /* gabrielle  */ { L"where is everyone, honestly.", L"hmph. i'm not lonely. ...i'm lonely.", L"who's going to admire my ribbon.", L"ugh, nobody's here." },
    /* cici       */ { L"where's everybody?? :(", L"hello?? :3 ...hello?", L"my box is lonely", L"i miss my friends ;-;" },
    /* elia       */ { L"how quiet it is~ too quiet~", L"where did my little ones go~", L"i don't like being alone, dear...", L"come back, everyone~" },
    /* noname     */ { L"where is everyone", L"huh? nobody's here", L"i'm alone? ...hm", L"hello? is anyone" },
    /* trey       */ { L"where are all my friends at", L"bro where is everyone", L"its so quiet bro", L"anyone wanna hang out" },
    /* circuit    */ { L"bro where's everyone at", L"nobody to play schack with", L"anybody wanna run some wads", L"it's so empty in here" },
    /* pierre     */ { L"where is everyone...", L"so quiet...", L"nobody to share a sandwich with...", L"bonjour...? anyone..." },
    /* rock       */ { L"Where is everyone?", L"Nobody to test RockOS on!", L"It's so quiet in here!", L"Hello? Anyone want to try Slate?" },
    /* kai        */ { L"Where is everyone?", L"誰もいませんか？", L"没有人吗？", L"It is quiet here." },
    /* playerz    */ { L"Hey Chat, where is everyone", L"Is anyone here", L"Nobody to ask", L"Hey Chat?" },
    /* dew        */ { L"where is everyone, dumbass", L"nobody here. go figure", L"it's quiet. i hate it", L"fine. come back. i guess" },
    /* maxi       */ { L"Hallå? Where is everyone?", L"Oj, it's so quiet", L"Nobody to talk trains with", L"Hej? Anyone?" },
    /* aaden      */ { L"where are all my friends at", L"bro where is everyone", L"guys? get jumpline on itch.io? guys?", L"nobody here to hear about jumpline" },
};
