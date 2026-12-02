module Utils.TimeUtils exposing (..)

import Time exposing (Month(..), Weekday(..))


toMonth : Time.Zone -> Time.Posix -> Int
toMonth zone time =
    case Time.toMonth zone time of
        Time.Jan ->
            1

        Time.Feb ->
            2

        Time.Mar ->
            3

        Time.Apr ->
            4

        Time.May ->
            5

        Time.Jun ->
            6

        Time.Jul ->
            7

        Time.Aug ->
            8

        Time.Sep ->
            9

        Time.Oct ->
            10

        Time.Nov ->
            11

        Time.Dec ->
            12


weekdayToString : Time.Weekday -> String
weekdayToString weekday =
    case weekday of
        Time.Mon ->
            "Пн"

        Time.Tue ->
            "Вт"

        Time.Wed ->
            "Ср"

        Time.Thu ->
            "Чт"

        Time.Fri ->
            "Пт"

        Time.Sat ->
            "Сб"

        Time.Sun ->
            "Вс"
