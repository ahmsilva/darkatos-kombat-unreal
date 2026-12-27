# medidas dos dois corpos do Dedos, em metros no modelo de 1,80 m: o de sempre e o Soberano (a transformação). DK_QUEM diz qual. Lado esquerdo = x positivo; a frente é -y
import os
BASE=dict(
 TRONCO=[('Hips',None,(0,-.008,.95)),('Spine','Hips',(0,-.012,1.05)),('Spine1','Spine',(0,-.012,1.17)),('Spine2','Spine1',(0,.004,1.29)),('Neck','Spine2',(0,.036,1.472)),('Head','Neck',(0,.018,1.562)),('HeadTop_End','Head',(0,.0,1.8))],
 BRACO=[('Shoulder','Spine2',(.04,.012,1.445)),('Arm','Shoulder',(.202,.024,1.420)),('ForeArm','Arm',(.320,.021,1.158)),('Hand','ForeArm',(.434,-.070,.970)),
  ('HandThumb1','Hand',(.432,-.112,.918)),('HandThumb2','HandThumb1',(.4215,-.1445,.882)),('HandThumb3','HandThumb2',(.4155,-.159,.857)),
  ('HandIndex1','Hand',(.470,-.157,.884)),('HandIndex2','HandIndex1',(.479,-.1774,.8438)),('HandIndex3','HandIndex2',(.4787,-.1867,.8165)),
  ('HandMiddle1','Hand',(.485,-.138,.880)),('HandMiddle2','HandMiddle1',(.5005,-.1526,.827)),('HandMiddle3','HandMiddle2',(.499,-.156,.798)),
  ('HandRing1','Hand',(.490,-.117,.877)),('HandRing2','HandRing1',(.507,-.1240,.829)),('HandRing3','HandRing2',(.5092,-.1273,.8013)),
  ('HandPinky1','Hand',(.490,-.096,.876)),('HandPinky2','HandPinky1',(.5085,-.0934,.835)),('HandPinky3','HandPinky2',(.507,-.0944,.811))],
 PONTA={'HandThumb3':(.410,-.171,.838),'HandIndex3':(.4775,-.192,.788),'HandMiddle3':(.4998,-.1605,.768),'HandRing3':(.510,-.1285,.773),'HandPinky3':(.5079,-.0956,.786)},
 PERNA=[('UpLeg','Hips',(.095,-.018,.92)),('Leg','UpLeg',(.143,.000,.505)),('Foot','Leg',(.186,.042,.10)),('ToeBase','Foot',(.211,-.080,.03)),('Toe_End','ToeBase',(.222,-.145,.03))],
 OLHO=(.0335,-.0705,1.6475), DEDO_X=.44, POLEGAR=(.38,.4395,.878), CABECA=0., PUNHO=.92)
SOBERANO=dict(
 TRONCO=[('Hips',None,(0,-.040,.95)),('Spine','Hips',(0,-.052,1.05)),('Spine1','Spine',(0,-.058,1.17)),('Spine2','Spine1',(0,-.036,1.29)),('Neck','Spine2',(0,.008,1.472)),('Head','Neck',(0,-.018,1.562)),('HeadTop_End','Head',(0,-.045,1.8))],
 BRACO=[('Shoulder','Spine2',(.04,.004,1.445)),('Arm','Shoulder',(.216,.018,1.420)),('ForeArm','Arm',(.342,.002,1.160)),('Hand','ForeArm',(.446,-.089,.974)),
  ('HandThumb1','Hand',(.444,-.129,.922)),('HandThumb2','HandThumb1',(.433,-.165,.888)),('HandThumb3','HandThumb2',(.428,-.178,.863)),
  ('HandIndex1','Hand',(.484,-.163,.888)),('HandIndex2','HandIndex1',(.4911,-.1805,.846)),('HandIndex3','HandIndex2',(.4915,-.190,.8176)),
  ('HandMiddle1','Hand',(.499,-.147,.883)),('HandMiddle2','HandMiddle1',(.5095,-.157,.831)),('HandMiddle3','HandMiddle2',(.5094,-.160,.802)),
  ('HandRing1','Hand',(.501,-.125,.880)),('HandRing2','HandRing1',(.511,-.1238,.835)),('HandRing3','HandRing2',(.515,-.124,.807)),
  ('HandPinky1','Hand',(.500,-.104,.880)),('HandPinky2','HandPinky1',(.513,-.0985,.843)),('HandPinky3','HandPinky2',(.5155,-.097,.822))],
 PONTA={'HandThumb3':(.420,-.1855,.841),'HandIndex3':(.490,-.1935,.790),'HandMiddle3':(.511,-.162,.773),'HandRing3':(.5165,-.123,.780),'HandPinky3':(.519,-.095,.801)},
 PERNA=[('UpLeg','Hips',(.098,-.038,.92)),('Leg','UpLeg',(.156,-.002,.505)),('Foot','Leg',(.200,.052,.10)),('ToeBase','Foot',(.226,-.057,.03)),('Toe_End','ToeBase',(.238,-.122,.03))],
 OLHO=(.0335,-.1215,1.6535), DEDO_X=.452, POLEGAR=(.39,.449,.882), CABECA=-.04, PUNHO=.92, MANTO=(1.318,1.10)) # MANTO: onde termina o pano que ficou no corpo e onde começa o cinto
M=SOBERANO if os.environ.get('DK_QUEM')=='Soberano' else BASE
