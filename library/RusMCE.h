! ===========================================================================
!
!   RusMCE.h:
!   Source encoding: UTF-8 without BOM
!   Системный модуль для русской грамматики
!   (генератор падежей, проверка глаголов, пр.)
!
!   Copyright (C) 2003 Gayev D.G.
!   SPDX-License-Identifier: LGPL-2.0-only
!
! ---------------------------------------------------------------------------

System_file;

Constant Tlimit = 31;     ! (не больше)
Array  Tbuffer --> 3+TLimit;
Array  Tparse --> Tlimit;

! DL: слегка модифицированная версия для DictionaryLookup
! (из "ParserM.h")

[ DL buf len
  i;

  if (len == 0 || len > Tlimit) return 0;

  Tbuffer-->0 = len;
  for (i = 0: i ~= len: i ++) Tbuffer-->(1+i) = buf-->i;
  Tbuffer-->(1+len) = 0;

  VM_Tokenise(Tbuffer, Tparse);
  return Tparse-->1;
];

! DLx:
! как DL, но для поиска элементов словаря на 'term'

[ DLx buf len term
  i;
  if (len == 0 || len >= Tlimit) return 0;

  Tbuffer-->0 = len+1;
  for (i = 0: i ~= len: i ++) Tbuffer-->(1+i) = buf-->i;
  Tbuffer-->(1+len) = term;
  Tbuffer-->(2+len) = 0;

  VM_Tokenise(Tbuffer, Tparse);
  return Tparse-->1;
];

[ CyrCharToUpperUni ch;
  if (ch >= $0430 && ch <=$044F) {
    return ch - 32;
  }
  if (ch == $0451) {
    return $0401; ! Ё
  }
  return ch;
];

Attribute fem_grammar;      ! (тип склонения женского рода)
Attribute anim_grammar;     ! (тип склонения одушевленного предмета)

Property casegen;     ! (необязательный собственный генератор падежей объекта)

! # падежей (нужно парсеру)
Constant LanguageCases = 6;

! Идентификаторы падежей
Constant csOff =  0;   ! Нет (отключить генератор падежей)

Constant csNom =  1;   ! Именительный падеж  (= номинатив)
Constant csGen =  2;   ! Родительный падеж (= генитив)
Constant csDat =  4;   ! Дательный падеж (= датив)
Constant csAcc =  8;   ! Винительный падеж (= аккузатив)
Constant csIns =  16;  ! Творительный падеж  (= инструментал)
Constant csPre =  32;  ! Предложный падеж  (= препозитив)

! Падеж по умолчанию для вывода ShortName
Global csDflt = csNom;

! Категории объекта
Constant ocSM =   1;  ! Единственное число / Мужской род
Constant ocSF =   2;  ! Единственное число / Женский род
Constant ocSN =   3;  ! Единственное число / Средний род
Constant ocPL =   4;  ! Множественное число

! Категория объекта
! определить категорию
[ objID obj;

  if (obj has pluralname)   return ocPL;
  else if (obj has neuter)  return ocSN;
  else if (obj has female)  return ocSF;
  else if (obj has fem_grammar) return ocSF;
  else        return ocSM;
];

! Род объекта (независимо от множественного числа).
[ objGender obj;
  if (obj has neuter) {
    return ocSN;
  } else if (obj has female || obj has fem_grammar) {
    return ocSF;
  } else {
    return ocSM;
  }
];

! (Режим отладки генератора падежей)
Constant DEBUG_CASES = false;

! Основная таблица падежных суффиксов

Constant ADJ_TOP = 64;

! SM_Req: запрос к таблице падежей (#nreq)
! (ед. число, мужской род)
[ SM_Req csID nreq prch animate _;
  _ = _;

  switch (nreq) {

  ! II склонение, на согласный:
  ! (дом, снег, баран, кнут, мир, парад, Онегин, Пушкин):
  ! -, -а, -у, -, -ом, -е
  0, 1:  switch (csID) {
  csNom:  return 0;
  csGen:  return 'а//';
  csDat:  return 'у//';
  csAcc:  if (animate) return 'а//'; else return 0;
  csIns:  if (nreq == 0) return 'ом'; else return 'ым';
  csPre:  return 'е//';
  }

  ! II склонение, на -ь:
  ! (снегирь, апрель, пароль, кремень, фонарь, окунь, медведь):
  ! -ь, -я, -ю, -ь, -ем, -е
  2:  switch (csID) {
  csNom:  return 'ь//';
  csGen:  return 'я//';
  csDat:  return 'ю//';
  csAcc:  if (animate) return 'я//'; else return 'ь//';
  csIns:  return 'ем';
  csPre:  return 'е//';
  }

  ! II склонение, на -й:
  ! (иней, лакей, зной, май) -> окончание в предл. падеже -е:
  ! (литий, планетарий, крематорий, Евгений, Василий) -> окончание в предл. падеже -и:
  ! -й, -я, -ю, -й, -ем, -е/и
  3:  switch (csID) {
  csNom:  return 'й//';
  csGen:  return 'я//';
  csDat:  return 'ю//';
  csAcc:  if (animate) return 'я//'; else return 'й//';
  csIns:  return 'ем';
  csPre:
    if (prch == 'и') {
      return 'и//';
    } else {
      return 'е//';
    }
  }

  ! I склонение, на -а
  ! (домина, мужчина, папа, растяпа, дедушка, юноша, слуга, воевода, сирота,
  !  Никита, Кузьма, громила, глава, Савва, плакса, подлиза, убийца)
  ! -а, -и/ы, -е, -у, -ой/ей, -е
  4: switch (csID) {
    csNom:  return 'а//';
    csGen:
      switch (prch) {
        'н', 'д', 'р', 'п', 'т', 'м', 'л', 'в', 'с', 'з', 'ц':
          return 'ы//';
        default:
          return 'и//';
      }
    csDat:  return 'е//';
    csAcc: return 'у//';
    csIns:
      switch (prch) {
        'ж', 'ш', 'ц':
          return 'ей';
        default:
          return 'ой';
      }
    csPre:  return 'е//';
  }

  ! I склонение, на -я:
  ! (дядя, тятя, дедуля, батя, судья, тихоня, грязнуля)
  ! -я, -и, -е, -ю, -ей, -е
  5: switch (csID) {
    csNom:  return 'я//';
    csGen:  return 'и//';
    csDat:  return 'е//';
    csAcc:  return 'ю//';
    csIns:  return 'ей';
    csPre:  return 'е//';
  }

  ! II склонение, на о:
  ! (домишко, городишко, лесишко, голосишко, батько, дядько, Гаврило):
  ! -о, -и/ы, -у/е, -о/у, -ом/ой, -е
  6:  switch (csID) {
  csNom:  return 'о//';
  csGen:  if (prch == 'л') return 'ы//'; return 'и//';
  csDat:  if (animate) return 'е//'; else return 'у//';
  csAcc:  if (animate) return 'у//'; else return 'о//';
  csIns:  if (animate) return 'ой'; else return 'ом';
  csPre:  return 'е//';
  }

  ! II склонение, на е:
  ! (домище, городище, котище, ножище, волчище, паучище, голосище, носище, ветрище):
  ! -е, -а, -у, -е, -ем, -е
  7:  switch (csID) {
  csNom:  return 'е//';
  csGen:  return 'а//';
  csDat:  return 'у//';
  csAcc:  return 'е//';
  csIns:  return 'ем';
  csPre:  return 'е//';
  }

  ! Прилагательные, на -ый:
  ! (красный, белый, сильный, здоровый):
  ! -ый, -ого, -ому, -ый, -ым, -ом
  64:   switch (csID) {
  csNom:  return 'ый';
  csGen:  return 'ого';
  csDat:  return 'ому';
  csAcc:  if (animate) return 'ого'; else return 'ый';
  csIns:  return 'ым';
  csPre:  return 'ом';
    }

  ! Прилагательные, на -ой:
  ! (большой, злой, плохой, лихой, нагой):
  ! -ой, -ого, -ому, -ой, -ым, -ом
  65:   switch (csID) {
  csNom:  return 'ой';
  csGen:  return 'ого';
  csDat:  return 'ому';
  csAcc:  if (animate) return 'ого'; else return 'ой';
  csIns:  
    switch (prch) {
      'г', 'к', 'х', 'ж', 'ш', 'ч', 'щ':
        return 'им';
      default:
        return 'ым';
    }
  csPre:  return 'ом';
  }

  ! Прилагательные, на -ий:
  ! (синий, сладкий, средний, хороший, сущий, свежий, горячий, тихий, горький, долгий):
  ! -ий, -его, -ему, -ий, -им, -ем
  66:   switch (csID) {
  csNom:  return 'ий';
  csGen:
    switch (prch) {
      'г', 'к', 'х':
        return 'ого';
      default:
        return 'его';
    }
  csDat:
    switch (prch) {
      'г', 'к', 'х':
        return 'ому';
      default:
        return 'ему';
    }
  csAcc:
    if (animate) {
      switch (prch) {
        'г', 'к', 'х':
          return 'ого';
        default:
          return 'его';
      }
    } else {
      return 'ий';
    }
  csIns:  return 'им';
  csPre:  
    switch (prch) {
      'н', 'ж', 'ш', 'ч', 'щ':
        return 'ем';
      default:
        return 'ом';
    }
  }

  } ! switch (nreq)

return -1;
];  ! SM_Req

! SF_Req: запрос к таблице падежей (#nreq)
! (ед. число, женский род)
[ SF_Req csID nreq prch animate _;
  prch = prch;
  animate = animate;
  _ = _;

  switch (nreq) {

  ! I склонение, на -а:
  ! (вода, стрела, зола, комната, книга, рука, сваха, сажа, каша, круча, чаща, птица):
  ! -а, -ы/и, -е, -у, -ой/ей, -е
  0:  switch (csID) {
  csNom:  return 'а//';
  csGen:
    switch (prch) {
      'г', 'к', 'х', 'ж', 'ш', 'ч', 'щ':
        return 'и//';
      default:
        return 'ы//';
    }
  csDat:  return 'е//';
  csAcc:  return 'у//';
  csIns:
    switch (prch) {
      'ж', 'ш', 'ч', 'щ', 'ц':
        return 'ей';
      default:
        return 'ой';
    }
  csPre:  return 'е//';
  }

  ! I склонение, на -я:
  ! (земля, башня, деревня, сессия, лекция, пародия, агония):
  ! -я, -и, -е/и, -ю, -ей, -е/и
  1:  switch (csID) {
  csNom:  return 'я//';
  csGen:  return 'и//';
  csDat:  if (prch == 'и') return 'и//'; return 'е//';
  csAcc:  return 'ю//';
  csIns:  return 'ей';
  csPre:  if (prch == 'и') return 'и//'; return 'е//';
    }

  ! III склонение, на -ь:
  ! (метель, ночь, медь, осень):
  ! -ь, -и, -и, -ь, -ью, -и
  2:  switch (csID) {
  csNom:  return 'ь//';
  csGen:  return 'и//';
  csDat:  return 'и//';
  csAcc:  return 'ь//';
  csIns:  return 'ью';
  csPre:  return 'и//';
    }

  ! Прилагательные и существительные, на -ая:
  ! (красная, большая, приятная, столовая, гостиная, запятая, прихожая, рабочая, нищая, младшая):
  ! -ая, -ой/ей, -ой/ей, -ую, -ой/ей, -ой/ей
  64, 65: switch (csID) {
  csNom:  return 'ая';
  csGen:  if (nreq == 64) return 'ой'; else return 'ей';
  csDat:  if (nreq == 64) return 'ой'; else return 'ей';
  csAcc:  return 'ую';
  csIns:  if (nreq == 64) return 'ой'; else return 'ей';
  csPre:  if (nreq == 64) return 'ой'; else return 'ей';
    }

  ! Прилагательные, на -яя:
  ! (синяя, средняя):
  ! -яя, -ей, -ей, -юю, -ей, -ей
  66: switch (csID) {
  csNom:  return 'яя';
  csGen:  return 'ей';
  csDat:  return 'ей';
  csAcc:  return 'юю';
  csIns:  return 'ей';
  csPre:  return 'ей';
    }

  } ! switch (nreq)

return -1;
];  ! SF_Req

! SN_Req: запрос к таблице падежей (#nreq)
! (ед. число, средний род)
[ SN_Req csID nreq prch animate _;
  prch = prch;
  animate = animate;
  _ = _;

  switch (nreq) {

  ! II склонение, на -о:
  ! (облако, озеро, утро, ведро, зеркало):
  ! -о, -а, -у, -о, -ом, -е
  0:  switch (csID) {
  csNom:  return 'о//';
  csGen:  return 'а//';
  csDat:  return 'у//';
  csAcc:  return 'о//';
  csIns:  return 'ом';
  csPre:  return 'е//';
    }

  ! II склонение, на -е:
  ! (поле, ложе, море, платье, известие, занятие, приветствие, мышление):
  ! -е, -я, -ю, -е, -ем, -е/и
  1:  switch (csID) {
  csNom:  return 'е//';
  csGen:  return 'я//';
  csDat:  return 'ю//';
  csAcc:  return 'е//';
  csIns:  return 'ем';
  csPre:  if (prch == 'и') return 'и//'; return 'е//';
    }

  ! Разносклоняемое, на -я:
  ! (время, племя, имя, знамя):
  ! -я, -ени, -ени, -я, -енем, -ени
  2:  switch (csID) {
  csNom:  return 'я//';
  csGen:  return 'ени';
  csDat:  return 'ени';
  csAcc:  return 'я//';
  csIns:  return 'енем';
  csPre:  return 'ени';
    }

  ! Прилагательные, на -ое:
  ! (красное, малое, мертвое, дорогое, высокое, тихое, чухое, большое, горячее, общее):
  ! -ое, -ого, -ому, -ое, -ым/им, -ом
  64: switch (csID) {
  csNom:  return 'ое';
  csGen:  return 'ого';
  csDat:  return 'ому';
  csAcc:  return 'ое';
  csIns:
    switch (prch) {
      'г', 'к', 'х', 'ж', 'ш', 'ч', 'щ':
        return 'им';
      default:
        return 'ым';
    }
  csPre:  return 'ом';
    }

  ! Прилагательные, на -ее:
  ! (синее, среднее, летнее, древнее):
  ! -ее, -его, -ему, -ее, -им, -ем
  65: switch (csID) {
  csNom:  return 'ее';
  csGen:  return 'его';
  csDat:  return 'ему';
  csAcc:  return 'ее';
  csIns:  return 'им';
  csPre:  return 'ем';
    }

  } ! switch (nreq)

return -1;
];  ! SN_Req

! PL_Req: запрос к таблице падежей (#nreq)
! (мн. число)
[ PL_Req csID nreq prch animate gender;

  if (animate && csID == csAcc) {
    csID = csGen;
  }

  switch (nreq) {

  ! TMP: нерегулярность Gen Pl

  0, 1, 2: switch (prch) {
    'г', 'х', 'к':
      ! Множественное, на -и (-ги, -хи, -ки):
      ! (овраги, круги, катки, орехи, замки), окончание в род. падеже -ов:
      ! (сапоги, чулки), окончание в род. падеже нулевое:
      ! (ученики, мальчики, волки, быки), окончание в род. падеже -ов, animate, csAcc => csGen:
      ! (сороки, табакерки, скакалки, скалки), окончание в род. падеже нулевое, если женский род:
      ! (яблочки, словечко, сердечки, гнёздышки, зёрнышки, яблоки, веки), окончание в род. падеже нулевое, если средний род:
      ! (очки), окончание в род. падеже -ов, если средний род:
      switch (csID) {
        csNom:  return 'и//';
        csGen:
          switch (gender) {
            ocSF: return 0;
            ocSN:
              if (nreq == 0) {
                return 0;
              } else {
                return 'ов';
              }
            default:
              if (nreq == 0) {
                return 'ов';
              } else {
                return 0;
              }
          }
        csDat:  return 'ам';
        csAcc:  return 'и//';
        csIns:  return 'ами';
        csPre:  return 'ах';
      }
    'ж', 'ш', 'щ', 'ч':
      ! Множественное, на -и (-жи, -ши, -чи):
      ! (экипажи, ножи, этажи, миражи, пейзажи, вожжи), окончание в род. падеже -ей:
      ! (пажи, стражи, моржи, ежи, стрижи), окончание в род. падеже -ей, animate, csAcc => csGen:
      ! (кожи, лужи, ложи, рожи, кражи), окончание в род. падеже нулевое:

      ! (уши, камыши, шалаши, марши, гуляши), окончание в род. падеже -ей:
      ! (мыши, ерши, вши, малыши, торгаши), окончание в род. падеже -ей, animate, csAcc => csGen:
      ! (крыши, души, туши, чаши, ниши), окончание в род. падеже нулевое:

      ! (плащи, борщи, овощи, плющи, хвощи, вещи), окончание в род. падеже -ей:
      ! (лещи, клещи, товарищи, хрущи, хлыщи), окончание в род. падеже -ей, animate, csAcc => csGen:
      ! (рощи, чащи, гущи, тёщи, лапищи, ручищи), окончание в род. падеже нулевое:
      ! (тёщи, рыбищи, бабищи, жучищи), окончание в род. падеже нулевое, animate, csAcc => csGen:

      ! (врачи, ключи, мечи, лучи, кирпичи, палачи), окончание в род. падеже -ей:
      ! (грачи, ткачи, богачи, силачи, лихачи), окончание в род. падеже -ей, animate, csAcc => csGen:
      ! (дачи, тучи, кучи, плечи, передачи), окончание в род. падеже нулевое:
      switch (csID) {
        csNom:  return 'и//';
        csGen:
          if (nreq == 0) {
            return 'ей';
          } else {
            return 0;
          }
        csDat:  return 'ам';
        csAcc:  return 'и//';
        csIns:  return 'ами';
        csPre:  return 'ах';
      }
    'л', 'н', 'т', 'п', 'д', 'з', 'р':
      ! Множественное, на -и (-ли, -ни, -ти, -пи, -ди, -зи, -ри):
      ! (гантели, качели, водоросли, кегли, цели), окончание в род. падеже -ей:
      ! (стили, рули, костыли, стебли, портфели, пароли), окончание в род. падеже -ей:
      ! (грабли, ходули, недели, вафли, сабли), окончание в род. падеже -ь:
      ! (цапли, косули, бабули, дедули, грязнули, красотули), окончание в род. падеже -ь, animate, csAcc => csGen: 

      ! (тени, ступени, пни, простыни, дни, камни), окончание в род. падеже -ей:
      ! (олени, тюлени, лани, кони, лини), окончание в род. падеже -ей, animate, csAcc => csGen:
      ! (бани, кухни, деревни, святыни, пустыни), окончание в род. падеже -ь:
      ! (богини, барыни, няни, героини, барышни), окончание в род. падеже -ь, animate, csAcc => csGen:
      ! (вишни, песни, пекарни, пашни, басни), окончание в род. падеже нулевое.

      ! (части, власти, новости, кисти, сети), окончание в род. падеже -ей:
      ! (гости, дети, тёти, тести, бати), окончание в род. падеже -ей, animate, csAcc => csGen:

      ! (степи, цепи, топи, копи, насыпи, крепи), окончание в род. падеже -ей:
      ! (выпи), окончание в род. падеже -ей, animate, csAcc => csGen:

      ! (дожди, гвозди, жёлуди, груди, жерди, пряди), окончание в род. падеже -ей:
      ! (дяди, вожди, лебеди, медведи, лошади), окончание в род. падеже -ей, animate, csAcc => csGen:

      ! (грязи, связи, мази, перевязи, вязи), окончание в род. падеже -ей:
      ! (мрази, князи, ферзи), окончание в род. падеже -ей, animate, csAcc => csGen:

      ! (словари, фонари, сухари, алтари, двери, ноздри), окончание в род. падеже -ей:
      ! (секретари, лекари, бунтари, цари, звери, матери), окончание в род. падеже -ей, animate, csAcc => csGen:
      switch (csID) {
        csNom:  return 'и//';
        csGen:
          switch (nreq) {
            0: return 'ей';
            1: return 'ь//';
            2: return 0;
          }
        csDat:  return 'ям';
        csAcc:  return 'и//';
        csIns:  return 'ями';
        csPre:  return 'ях';
      }
    default:
      ! Множественное, на -и (-ои, -еи, -аи, -ии):
      ! (бои, музеи, трамваи, сараи, слои, критерии, санатории), окончание в род. падеже -ев:
      ! (герои, евреи, попугаи, гении), окончание в род. падеже -ев, animate, csAcc => csGen:
      ! (лекции, копии, идеи, змеи, стаи, сваи), окончание в род. падеже -й, если женский род:
      switch (csID) {
        csNom:  return 'и//';
        csGen:  
          if (gender == ocSF) {
            return 'й//';
          } else {
            return 'ев';
          }
        csDat:  return 'ям';
        csAcc:  return 'и//';
        csIns:  return 'ями';
        csPre:  return 'ях';
      }
  }

  ! Множественное, на -ы:
  ! (столы, мосты, заводы, цветы, шкафы, огурцы), окончание в род. падеже -ов:
  ! (отцы, тигры, скаты, студенты, актеры, авторы), окончание в род. падеже -ов, animate, csAcc => csGen:
  ! (месяцы, танцы, огурцы, хлебцы, колодцы, пяльцы), окончание в род. падеже -ев:
  ! (немцы, старцы, беженцы, индейцы, владельцы), окончание в род. падеже -ев, animate, csAcc => csGen:
  ! (комнаты, квартиры, головы, скалы, лампы), окончание в род. падеже нулевое:
  ! (рыбы, солдаты, сестры, птицы, сироты), окончание в род. падеже нулевое, animate, csAcc => csGen:
  ! -ы, -ов/-ев/-, -ам/-ям, -и, -ами/-ями, -ах/-ях
  3, 4, 5:  switch (csID) {
  csNom:  return 'ы//';
  csGen:
    switch (nreq) {
      3: return 'ов';
      4: return 'ев';
      5: return 0;
    }
  csDat:  return 'ам';
  csAcc:  return 'ы//';
  csIns:  return 'ами';
  csPre:  return 'ах';
    }

  ! Множественное, на -а:
  ! (облака, дома, номера, города, леса, острова), окончание в род. падеже -ов:
  ! (слова, окна, дела, тела, колеса, небеса), окончание в род. падеже нулевое:
  ! (мастера, повара, господа, доктора), окончание в род. падеже -ов, animate, csAcc => csGen:
  ! (котята, телята, утята, ребята, существа, божества), окончание в род. падеже нулевое, animate, csAcc => csGen:
  ! -а, -ов/-, -ам, -а, -ами, -ах
  6, 7:  switch (csID) {
  csNom:  return 'а//';
    csGen:
    if (nreq == 6) {
      return 'ов';
    } else {
      return 0;
    }
  csDat:  return 'ам';
  csAcc:  return 'а//';
  csIns:  return 'ами';
  csPre:  return 'ах';
    }

  ! Множественное, на -я:
  ! (поля, моря, якоря, тополя, лагеря, ружья), окончание в род. падеже -ей:
  ! (учителя, егеря, друзья, князья, мужья, сыновья), окончание в род. падеже -ей, animate, csAcc => csGen:
  ! (края, листья, стулья, прутья, колья), окончание в род. падеже -ев:
  ! (братья, зятья, подмастерья, кумовья), окончание в род. падеже -ев, animate, csAcc => csGen:
  ! (здания, знания, события, ущелья, побережья), окончание в род. падеже -й:
  ! -я, -ев/ей/ий, -ям, -я, -ями, -ях
  8, 9, 10:  switch (csID) {
  csNom:  return 'я//';
  csGen:
    switch (nreq) {
      8: return 'ей';
      9: return 'ев';
      10: return 'й//';
    }
  csDat:  return 'ям';
  csAcc:  return 'я//';
  csIns:  return 'ями';
  csPre:  return 'ях';
    }

  ! Прилагательные, на -ые:
  ! (красные, опасные, тяжелые, новые, веселые):
  ! -ые, -ых, -ым, -ые, -ыми, -ых
  64: switch (csID) {
  csNom:  return 'ые';
  csGen:  return 'ых';
  csDat:  return 'ым';
  csAcc:  return 'ые';
  csIns:  return 'ыми';
  csPre:  return 'ых';
    }

  ! Прилагательные, на -ие:
  ! (синие, легкие, пологие):
  ! -ие, -их, -им, -ие, -ими, -их
  65: switch (csID) {
  csNom:  return 'ие';
  csGen:  return 'их';
  csDat:  return 'им';
  csAcc:  return 'ие';
  csIns:  return 'ими';
  csPre:  return 'их';
  }

  } ! switch (nreq)

return -1;
];  ! PL_Req

! CCaseEnd:
! перевести падежное окончание (start..end) в соответствующий падеж (csID)
! ocFN - генератор окончаний; disc - дискриминатор; prch - символ перед окончанием
[ CCaseEnd start end csID ocFN disc prch animate gender
  i u v;

  v = DL (start, (end-start)/4);

  ! Выполнить поиск по таблицам...
  for (i = 0: : ++ i) {
    u = indirect (ocFN, csNom, i, prch, animate, gender);

    if (u == -1) { 
      if (i >= ADJ_TOP) ! (больше нет вариантов)
        { print "?"; return; }
      else      ! (прилагательные)
       { i = ADJ_TOP - 1; }
    } else if (u == v) {

      if (disc) { -- disc; continue; }

      if (csID ~= csNom) {
        u = indirect (ocFN, csID, i, prch, animate, gender);
      }

      if (u) print (address) u;
      return;
    }
  }
];

! Специфичная версия для 'LanguageRefers'

[ EndingLookup addr len csID prch
  v u ocFN i gender;

  if (csID == 0) rtrue;     !! (любой падеж допустим)

  if (len ~= 0) {
    v = DL (addr, len);
    if (v == 0) rfalse;
  }
  else v = 0;

  ocFN = SM_Req;
  gender = ocSM;

  for (::) {
    for (i = 0: : ++ i) {
      u = indirect (ocFN, csID, i, prch, false, gender);

      if (u == -1) {
        if (i >= ADJ_TOP) break;  ! (больше нет вариантов)
        else i = ADJ_TOP - 1;   ! (прилагательные)
      }
      else if (u == v) {
        rtrue;
      }
      else {
        u = indirect (ocFN, csID, i, prch, true, gender);
        if (u == v) rtrue;
      }
    }

    switch (ocFN) {
      SM_Req:
        ocFN = SF_Req;
        gender = ocSF;
      SF_Req:
        ocFN = SN_Req;
        gender = ocSN;
      SN_Req:
        ocFN = PL_Req;
        gender = ocSM;
      PL_Req:
        switch (gender) {
          ocSM: gender = ocSF;
          ocSF: gender = ocSN;
          ocSN: return false; ! (больше нет вариантов)
        }
    }
  }
];

!
! Проверить корректность глагольного суффикса
!
[ IsVerbSuffix start len;

  ! ("-ся|-сь": убрать)
  if (len >= 2 && start-->(len-2) == 'с' && start-->(len-1) == 'я' or 'ь')
    len = len - 2;

  if (len == 1 && start-->0 == 'и' or 'ь') rtrue;

  ! "[аеиоуыюя]([ийь]|ть)"
  if (start-->0 == 'а' or 'е' or 'и' or 'о' or 'у' or 'ы' or 'ю' or 'я') {
    start = start + 4;
    len--;

    if (len == 1 && start-->0 == 'й') rtrue;
  }

  ! "ти|ть"
  if (len == 2 && start-->0 == 'т' && start-->1 == 'ь' or 'и') rtrue;

  ! "нь|ни|нуть"
  if (start-->0 == 'н' &&
     ((len == 2 && start-->1 == 'и' or 'ь') ||
      (len == 4 && start-->1 == 'у' && start-->2 == 'т' && start-->3 == 'ь')))
    rtrue;

  rfalse;
];

!
! Проверить корректность глагольного префикса
!
[ IsVerbPrefix start len
  w;

  w = DL (start, len);
  if (w == 0) return false;

  return w ==
  'в//' or 'вз' or 'во' or 'вы' or
  'до' or
  'за' or
  'из' or 'ис' or
  'на' or
  'о//' or 'об' or 'обо' or 'от' or 'ото' or
  'по' or 'под' or 'подо' or 'пре' or 'при' or 'про' or 'пере' or
  'раз' or 'рас' or
  'с//' or 'со' or 'съ' or 'у//';
];

!
! Проверить корректность глагола (#wnum)
!
[ LanguageIsVerb buffer parse wnum
  adr beg len end w;

  adr = buffer + (parse-->(wnum*3))*4; 
  len = parse-->(wnum*3-1);

  w = DLx (adr, len, '!');
  if (w) return w;
  
  for (end = len: end > 0: -- end) {
    if (end == len || IsVerbSuffix (adr + end * 4, len - end))
      for (beg = 0: beg < end: ++ beg)
        if (beg == 0 || IsVerbPrefix (adr, beg)) {
          w = DL (adr + beg * 4, end - beg);
          if (w ~= 0 && (w->#dict_par1 & 1) ~= 0)
            return w;       ! (verb entry found)
        }
  }

  return 0;
];

! Расшифровка глаголов (LanguageVerb):
! просмотреть объекты в VerbDepot

[ LanguageVerb word
  obj;

  objectloop (obj in VerbDepot) {
  if (WordInProperty (word, obj, name))
    { print (object) obj; rtrue; }
  }

  rfalse;
];

! Падеж по умолчанию для вывода LanguageRefers
Global csLR = 0;
Global csLRU = 0;

! Обработчик соответствующего символа парсера
[ c_token idtok csID
  retval;

  csLR = csID;
  csLRU = csID; ! последний падеж, который вызывался

  retval = ParseToken (ELEMENTARY_TT, idtok);

  csLR = 0;

  return retval;
];

! Последний символ краткого имени объекта (short name), без хвостовых «!».
! Пустое имя или только «!» → 0.
[ GetNameLastChar obj
  i;

  Scratch-->0 = VM_PrintToBuffer(Scratch, ScrLen, obj);
  i = Scratch-->0;

  while (i > 0 && Scratch-->i == '!') {
    --i;
  }

  if (i == 0) {
    return 0;
  }

  return Scratch-->i;
];

! LanguageRefers
! Запрос от парсера:
! может ли слово #wnum в данном контексте обращаться к объекту obj?

[ LanguageRefers obj wnum
  adr len end w csID;

  adr = WordAddress(wnum); len = WordLength(wnum);

  ! Для компасных направлений -- упрощенная обработка
  if (parent (obj) == Compass) {
    w = DL (adr, len);
    if (w ~= 0 && WordInProperty (w, obj, name)) rtrue;
    rfalse;
  }

  csID = csLR;

  for (end = len: end ~= 0: -- end) {
    w = DL (adr, end);
    if (w ~= 0 && WordInProperty (w, obj, name) && EndingLookup (adr + end * 4, len - end, csID, adr-->(end-1)))
      rtrue;
  }

  rfalse;
];

Constant ScrLen = 200;
Array Scratch --> ScrLen;

! CCase:
! перевести имя объекта (obj) в соответствующий падеж (csID)

[ CCase obj csID ucase as_obj
  i dlm limit ocFN lstch prch animate gender;

  #iftrue DEBUG_CASES;

  ! (отладочный вывод)
  csLabel (csID);
  print " (", (object) obj, ")";

  #ifnot;
  
  if (as_obj == false && obj == player) {
    if (ucase) {
      switch (csID) {
        csNom: print "Ты";
        csGen: print "Себя";
        csDat: print "Себе";
        csAcc: print "Себя";
        csIns: print "Собой";
        csPre: print "Себе";
      }
    } else {
      switch (csID) {
        csNom: print "ты";
        csGen: print "себя";
        csDat: print "себе";
        csAcc: print "себя";
        csIns: print "собой";
        csPre: print "себе";
      }
    }
    return;
  }

  switch (objID (obj)) {
    ocSM: ocFN = SM_Req;
    ocSF: ocFN = SF_Req;
    ocSN: ocFN = SN_Req;
    ocPL: ocFN = PL_Req;
    default:  return;
  }

  gender = objGender(obj);
  animate = obj has animate || obj has anim_grammar;

  if (csID ~= 0) {
    Scratch-->0 = VM_PrintToBuffer(Scratch, ScrLen, obj);
    
    if (ucase) {
      Scratch-->1 = CyrCharToUpperUni(Scratch-->1);
    }

    dlm = 0;
    lstch = 0; ! Last seen character (excluding '!', '/' and ' '). 
    prch = 0; ! Previous character.
    limit = Scratch-->0;
    for (i = 1: i <= limit: ++ i) {
      if (Scratch-->i == '/') {
        if (dlm == 0) { 
          dlm = Scratch + i * 4; 
          prch = lstch;
        } else {  
          CCaseF (obj, ocFN, csID, dlm + 4, Scratch + i * 4, prch, animate, gender);
          dlm = 0;
        }
      } else {  
        if (Scratch-->i ~= '!' or ' ') {
          lstch = Scratch-->i;
        }
        if (dlm ~= 0 && Scratch-->i == ' ') {
          CCaseF (obj, ocFN, csID, dlm + 4, Scratch + i * 4, prch, animate, gender);
          dlm = 0;
        }

        if (dlm == 0) print (char) (Scratch-->i);
      }
    }
!
    if (dlm ~= 0) { 
      CCaseF (obj, ocFN, csID, dlm + 4, Scratch + i * 4, prch, animate, gender); 
    }
  } else {
    print (object) obj;
  }

  #endif;
];

[ CCaseF obj ocFN csID beg end prch animate gender
  disc;

  ! (discriminator present?)
  while (end-->(-1) == '!') { end = end - 4; ++ disc; }

  if (obj provides casegen && obj.casegen (beg, end, csID));
  else CCaseEnd (beg, end, csID, ocFN, disc, prch, animate, gender);

];

! Вывод краткого имени объекта (через CCase)
[ LanguagePrintShortName obj
  sn;

  sn = short_name;

  if (obj provides sn && PrintOrRun(obj, sn, 1) ~= 0) rtrue;

  CCase (obj, csDflt, false);

  rtrue;
];

! Вывод списка в падеже csID
[ WriteListFromCase obj flag csID
  rval csSV;

  csSV = csDflt; csDflt = csID;

  rval = WriteListFrom (obj, flag);
  
  csDflt = csSV;
  return rval;
];

! Подходящее местоимение для 'obj'
[ Pronoun obj;
  print (string) (
    IIF (obj == player, "Ты", IIF (obj has pluralname, "Они",
    IIF (obj has female, "Она", IIF (obj has neuter, "Оно", "Он")))));
];

[ PronounS obj;
  print (string) (
    IIF (obj == player, "ты", IIF (obj has pluralname, "они",
    IIF (obj has female, "она", IIF (obj has neuter, "оно", "он")))));
];

! Относительное местоимение в предложном падеже, согласованное с 'obj'
! ("на котором", "на которой", "на которых")
[ WhomTX obj;

  switch (objID (obj)) {
    ocSM: print "котором ";
    ocSF: print "которой ";
    ocSN: print "котором ";
    ocPL: print "которых ";
  }
];

! Относительное местоимение в родительном падеже, согласованное с 'obj'
! ("внутри которого", "внутри которой", "внутри которых")
[ WhomTXGen obj;

  switch (objID (obj)) {
    ocSM: print "которого ";
    ocSF: print "которой ";
    ocSN: print "которого ";
    ocPL: print "которых ";
  }
];

! Относительное местоимение в творительном падеже, согласованное с 'obj'
! ("над которым", "над которой", "над которыми")
[ WhomTXIns obj;

  switch (objID (obj)) {
    ocSM: print "которым ";
    ocSF: print "которой ";
    ocSN: print "которым ";
    ocPL: print "которыми ";
  }
];

! Окончание краткой формы прилагательных/причастий, согласованных с 'obj'
! ("открыт[а|о|ы]", "пуст[а|о|ы]")
[ SAEnd obj;

  switch (objID (obj)) {
    ocSM: ;
    ocSF: print (address) 'а//';
    ocSN: print (address) 'о//';
    ocPL: print (address) 'ы//';
  }
];

! Окончание глаголов, согласованных с 'obj':
! (f1 ? 1-ое : 2-ое) спряжение;
!  f2 ? 'ют'/'ят' : 'ут'/'ат'
[ VEnd obj f1 f2;

  print (address) IIF (obj has pluralname,
    IIF (f1,
      IIF (f2, 'ют', 'ут'),
      IIF (f2, 'ят', 'ат')),
    IIF (f1, 'ет', 'ит'));
];

! Окончание глаголов: '-ет'/'-ут'
[ V1aEnd x; VEnd (x,  true,  false); ];

! Окончание глаголов: '-ет'/'-ют'
[ V1bEnd x; VEnd (x,  true, true); ];

! Окончание глаголов: '-ит'/'-ат'
[ V2aEnd x; VEnd (x, false,  false); ];

! Окончание глаголов: '-ит'/'-ят'
[ V2bEnd x; VEnd (x, false, true); ];

! Окончание глаголов в прошедшем времени
[ VPEnd noun;
  if (noun has pluralname)  {print "и"; rtrue;}
  else if (noun has neuter) {print "о"; rtrue;}
  else if (noun has female) {print "а"; rtrue;}
  else        {print ""; rtrue;}
];

!
! Обработчик беглых гласных
! (возвращает true если обработана)
!
[ ICVowel csID beg end ch0 ch1 ch0CSID;

  if (ch0CSID == 0) {
    ch0CSID = csNom | csAcc;
  }

  if ((beg == end && ch0 == 0) || (beg + 4 == end && beg-->0 == ch0)) {
    if (csID & ch0CSID) {
      if (ch0) print (char) ch0;
    }
    else { 
      if (ch1) print (char) ch1;
    }
    rtrue;
  }

  rfalse;
];

[ AEnd noun;
  if (noun has pluralname)  {print "ые"; rtrue;}
  else if (noun has neuter) {print "ое"; rtrue;}
  else if (noun has female) {print "ая"; rtrue;}
  else        {print "ый"; rtrue;}
  ]; 
[ AEnd2 noun;
  if (noun has pluralname)  {print "ие"; rtrue;}
  else if (noun has neuter) {print "ое"; rtrue;}
  else if (noun has female) {print "ая"; rtrue;}
  else        {print "ий"; rtrue;}
  ]; 
[ AEnd3 noun;
  if (noun has pluralname)  {print "ие"; rtrue;}
  else if (noun has neuter) {print "ое"; rtrue;}
  else if (noun has female) {print "ая"; rtrue;}
  else        {print "ой"; rtrue;}
  ]; 
[ PEnding1 n;
  if (n has pluralname) {print "ими"; rtrue;}
  if (n has female) {print "ой"; rtrue;}
  print "им"; rtrue;
];
[ PEnding2 n;
  if (n has pluralname) {print "ыми"; rtrue;}
  if (n has female) {print "ой"; rtrue;}
  print "ым"; rtrue;
];
[ GenIt n;
  if (n has female) {print "её"; rtrue;}
  if (n has pluralname) {print "их"; rtrue;}
  print "его"; rtrue;
];
[ GenIt2 n;
  print "н";
  if (n has female) {print "её"; rtrue;}
  if (n has pluralname) {print "их"; rtrue;}
  print "его"; rtrue;
];
[ DatIt n;
  if (n has female) {print "ей"; rtrue;}
  if (n has pluralname) {print "им"; rtrue;}
  print "ему"; rtrue;
]; 
[ DatIt2 n;
  print "н";
  if (n has female) {print "ей"; rtrue;}
  if (n has pluralname) {print "им"; rtrue;}
  print "ему"; rtrue;
]; 
[ InsIt n;
  if (n has female) {print "ей"; rtrue;}
  if (n has pluralname) {print "ими"; rtrue;}
  print "им"; rtrue;
]; 
[ InsIt2 n;
  print "н";
  if (n has female) {print "ей"; rtrue;}
  if (n has pluralname) {print "ими"; rtrue;}
  print "им"; rtrue;
]; 
