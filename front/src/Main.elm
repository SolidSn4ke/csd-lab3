module Main exposing (..)

import Bootstrap.Button as Button
import Bootstrap.CDN as CDN
import Bootstrap.Card as Card
import Bootstrap.Card.Block as Block
import Bootstrap.Grid as Grid
import Browser
import Html exposing (Html, div, text)
import Html.Attributes exposing (class)
import List exposing (foldl)
import String exposing (dropLeft, fromInt)
import Task
import Time
import TimeUtils exposing (toMonth, weekdayToString)


main : Program () Model Msg
main =
    Browser.element { init = init, update = update, subscriptions = subscriptions, view = view }


type Msg
    = Tick Time.Posix
    | AdjustTimeZone Time.Zone


type alias Model =
    { zone : Time.Zone
    , time : Time.Posix
    }


init : () -> ( Model, Cmd Msg )
init _ =
    ( { zone = Time.utc
      , time = Time.millisToPosix 0
      }
    , Cmd.batch [ Task.perform AdjustTimeZone Time.here, Task.perform Tick Time.now ]
    )


update : Msg -> Model -> ( Model, Cmd Msg )
update msg model =
    case msg of
        Tick newTime ->
            ( { model | time = newTime }, Cmd.none )

        AdjustTimeZone newZone ->
            ( { model | zone = newZone }, Cmd.none )


view : Model -> Html Msg
view model =
    Grid.container [ class "mt-2" ]
        [ CDN.stylesheet
        , Card.config []
            |> Card.header [] [ text "Таймер" ]
            |> Card.block []
                [ Block.titleH2 []
                    [ text <| dropLeft 1 <| foldl (\f s -> (++) (s ++ "/") <| fromInt <| f model.zone model.time) "" [ Time.toDay, toMonth, Time.toYear ]
                    , text " "
                    , text <| dropLeft 1 <| foldl (\f s -> (++) (s ++ ":") <| fromInt <| f model.zone model.time) "" [ Time.toHour, Time.toMinute, Time.toSecond ]
                    , text " "
                    , text <| weekdayToString <| Time.toWeekday model.zone model.time
                    ]
                , Block.custom <|
                    div []
                        [ Button.button [ Button.outlineInfo, Button.attrs [ class "mr-2" ] ] [ text "Синхронизировать время" ]
                        , Button.button [ Button.outlineSuccess ] [ text "Установить время" ]
                        ]
                ]
            |> Card.view
        ]


subscriptions : Model -> Sub Msg
subscriptions _ =
    Time.every 1000 Tick
