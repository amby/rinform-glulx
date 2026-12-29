Чтобы избежать регрессий, каждое новое изменение в коде библиотеки должно тестироваться.

## Запуск тестов

Тесты используют скрипт regtest от Эндрю Плоткина, см. http://eblong.com/zarf/plotex/regtest.html

1. Установить сам компилятор Inform для компиляции.
2. Установить интерпретатор [glulxe](https://www.ifwiki.org/Glulxe). В Arch Linux это пакет `glulxe-term` и код ориентируется на него.
3. Если (2) не вариант (macOS), то собрать `Glulxe/CheapGlk` (`dglulxe`) следующим образом:
    ```
    git clone https://github.com/erkyrath/cheapglk.git
    git clone https://github.com/erkyrath/glulxe.git
    cd cheapglk
    make
    cd ../glulxe
    make
    mv glulxe dglulxe
    ```
4. Установить любую актуальную версию Python3.
5. Проверить, что команда `inform` запускает компилятор, а команда `dglulxe` запускает интерпретатор dumbglulxe. Если это не так, вам придётся редактировать пути в скриптах.
6. Запустить `test.sh`

## Новый regtest-набор

Шаблон (не входит в `test.sh`, пока вы не скопируете его под новым именем):

| Файл | Назначение |
|---|---|
| `_Sources/template.inf` | Минимальная комната, один объект, `Include "RussiaG"`. |
| `_Tests/template.test` | Заголовок `** game:` / `** interpreter:` и один блок `*`. |

Проверка шаблона вручную:

```sh
cd tests
inform +../library,../libext +language_name=Russian -DG -Cu '$DICT_CHAR_SIZE=4' -Cu '$DICT_WORD_SIZE=12' -D _Sources/template.inf
python3 ./regtest.py _Tests/template.test --vital
```

После копирования (например, `version.inf` / `version.test`) добавьте в `test.sh` строку компиляции и строку `regtest.py` с теми же флагами, что у остальных наборов.

Набор `inflection`: после правок в `RusMCE.h` или `_Sources/inflection.inf` пересоберите `.ulx` и обновите золотой транскрипт:

```sh
cd tests
inform +../library,../libext +language_name=Russian -DG -Cu '$DICT_CHAR_SIZE=4' -Cu '$DICT_WORD_SIZE=12' -D _Sources/inflection.inf
python3 ./regtest.py _Tests/inflection.test --vital
```

Скрипт `regenerate_inflection_test.py` в репозитории может отсутствовать; при необходимости обновляйте `_Tests/inflection.test` вручную или добавьте регенератор по образцу из истории коммитов.

## Текущее покрытие кода тестами

Подробная таблица: `COVERAGE.md`. Наборы в `test.sh` (шестнадцать): `test`, `walking`, `basic_meta_verbs`, `ambiguity`, `declension`, `inflection`, `parser_declension`, `scoring`, `system`, `take_errors`, `pronouns_parser`, `numerals`, `session_meta`, `meta_debug`, `smart_cantgo`, `help_routines`.

- [x] Навигация (`walking.test`)
- [x] Игровые глаголы (`test.test`)
- [x] Уточнения (`ambiguity.test`)
- [x] Отказы Take n=4–13 (`take_errors.test`)
- [x] Печать падежных парадигм RusMCE (`inflection.test` — `мета! форм`, 51 блок)
- [x] Парсер падежей — зеркало `inflection.inf` (`parser_declension.test`, 87 блоков; см. `COVERAGE.md` §`parser_declension.test`)
- [x] Мн. ч. вин. и смешанные кейсы (`declension.test`)
- [x] Сохранение/загрузка, версия (`system.test`)
- [x] Счёт и извещения (`scoring.test`)
- [x] Числительные — вывод `PScore`/`PTurns`/`NEnd`, `LanguageNumbers` в `мета! трасс` (`numerals.test`); ввод «число + сущ.» в Take — не поддерживается (зафиксировано)
- [x] `fem_grammar`, `casegen` в парсере (`parser_declension`: мишка, камень; род. мн. «кошек» — ограничение, см. COVERAGE)
- [x] Местоимения на вводе (`pronouns_parser.test`: *ему*, *ей*, *их*; обратный порядок Give и regtest для `CommandsRead` — см. COVERAGE)
- [x] Транскрипт и запись команд (`session_meta.test`)
- [x] Отладочная `мета!` кроме `форм` (`meta_debug.test`)
- [x] `libext`: `SmartCantGo`, `HelpRoutines` (`smart_cantgo.test`, `help_routines.test`)
