module Main exposing (..)

import Api.Api exposing (RtcReading(..), baseUrl, setTimePayload, timeDecoder)
import Bootstrap.Button as Button
import Bootstrap.CDN as CDN
import Bootstrap.Card as Card
import Bootstrap.Card.Block as Block
import Bootstrap.Form as Form
import Bootstrap.Form.Input as Input
import Bootstrap.Form.Select as Select
import Bootstrap.Grid as Grid
import Bootstrap.Modal as Modal
import Browser
import Html exposing (Html, div, text)
import Html.Attributes as Attr exposing (class)
import Html.Events exposing (onSubmit)
import Http
import Json.Decode as Decode
import Json.Encode as Encode
import Time
import Utils.TimeUtils exposing (weekdayToString)


main : Program () Model Msg
main =
    Browser.element { init = init, update = update, subscriptions = subscriptions, view = view }


type Msg
    = Poll
    | TimeReceived (Result Http.Error RtcReading)
    | CloseModal
    | ShowModal
    | AnimateModal Modal.Visibility
    | ChangeDateTime String
    | ChangeWeekday String
    | SendTime
    | TimeSet (Result Http.Error String)


type alias Model =
    { reading : Maybe (Result Http.Error RtcReading)
    , inFlight : Bool
    , modalVisibility : Modal.Visibility
    , dateTime : String
    , weekday : String
    , saving : Bool
    , setError : Maybe String
    }


init : () -> ( Model, Cmd Msg )
init _ =
    ( { reading = Nothing
      , inFlight = True
      , modalVisibility = Modal.hidden
      , dateTime = ""
      , weekday = ""
      , saving = False
      , setError = Nothing
      }
    , getTime
    )


update : Msg -> Model -> ( Model, Cmd Msg )
update msg model =
    case msg of
        Poll ->
            if model.inFlight || model.saving then
                ( model, Cmd.none )

            else
                ( { model | inFlight = True }, getTime )

        TimeReceived reading ->
            ( { model | reading = Just reading, inFlight = False }, Cmd.none )

        CloseModal ->
            ( { model | modalVisibility = Modal.hidden }, Cmd.none )

        ShowModal ->
            ( { model | modalVisibility = Modal.shown }, Cmd.none )

        AnimateModal visibility ->
            ( { model | modalVisibility = visibility }, Cmd.none )

        ChangeDateTime value ->
            ( { model | dateTime = value, setError = Nothing }, Cmd.none )

        ChangeWeekday value ->
            ( { model | weekday = value, setError = Nothing }, Cmd.none )

        SendTime ->
            if model.inFlight || model.saving then
                ( model, Cmd.none )

            else
                case setTimePayload model.dateTime model.weekday of
                    Just payload ->
                        ( { model | saving = True, setError = Nothing }, setTime payload )

                    Nothing ->
                        ( { model | setError = Just "Укажи дату, время и день недели" }, Cmd.none )

        TimeSet result ->
            case result of
                Ok "OK,SET" ->
                    ( { model | saving = False, inFlight = True, modalVisibility = Modal.hidden }, getTime )

                Ok reply ->
                    ( { model | saving = False, setError = Just ("Ответ стенда: " ++ reply) }, Cmd.none )

                Err _ ->
                    ( { model | saving = False, setError = Just "Стенд не подтвердил установку времени" }, Cmd.none )


view : Model -> Html Msg
view model =
    Grid.container [ class "mt-2" ]
        [ CDN.stylesheet
        , Card.config []
            |> Card.header [] [ text "Часы стенда" ]
            |> Card.block []
                (viewReading model.reading
                    ++ [ Block.custom (Button.button [ Button.outlineInfo, Button.onClick ShowModal ] [ text "Установить время" ]) ]
                )
            |> Card.view
        , inputModal model
        ]


viewReading : Maybe (Result Http.Error RtcReading) -> List (Block.Item Msg)
viewReading reading =
    case reading of
        Just (Ok (ClockTime rtc)) ->
            [ Block.titleH2 [] [ text rtc.time ]
            , Block.text [] [ text (displayDate rtc.date ++ " " ++ weekdayToString rtc.weekday) ]
            , Block.text [] [ text (clockState rtc.state) ]
            ]

        Just (Ok (ClockError code)) ->
            [ Block.text [] [ text ("Ошибка часов (" ++ code ++ ")") ] ]

        Just (Err _) ->
            [ Block.text [] [ text "Не удалось получить показания часов" ] ]

        Nothing ->
            [ Block.text [] [ text "Ожидание показаний часов" ] ]


inputModal : Model -> Html Msg
inputModal model =
    Modal.config CloseModal
        |> Modal.withAnimation AnimateModal
        |> Modal.large
        |> Modal.header [] [ text "Установить время" ]
        |> Modal.body []
            [ Form.form [ Attr.id "set-time", onSubmit SendTime ]
                [ Form.group []
                    [ Form.label [ Attr.for "rtc-datetime" ] [ text "Дата и время" ]
                    , Input.datetimeLocal
                        [ Input.value model.dateTime
                        , Input.onInput ChangeDateTime
                        , Input.disabled model.saving
                        , Input.attrs
                            [ Attr.id "rtc-datetime"
                            , Attr.required True
                            , Attr.min "2000-01-01T00:00"
                            , Attr.max "2099-12-31T23:59:59"
                            , Attr.step "1"
                            ]
                        ]
                    ]
                , Form.group []
                    [ Form.label [ Attr.for "rtc-weekday" ] [ text "День недели" ]
                    , Select.select
                        [ Select.attrs [ Attr.id "rtc-weekday", Attr.required True ]
                        , Select.onChange ChangeWeekday
                        , Select.disabled model.saving
                        ]
                        (Select.item [ Attr.value "", Attr.selected (model.weekday == "") ] [ text "Выбери день недели" ]
                            :: List.indexedMap (weekdayOption model.weekday)
                                [ Time.Mon, Time.Tue, Time.Wed, Time.Thu, Time.Fri, Time.Sat, Time.Sun ]
                        )
                    ]
                , case model.setError of
                    Just message ->
                        div [ class "text-danger", Attr.attribute "role" "alert" ] [ text message ]

                    Nothing ->
                        text ""
                ]
            ]
        |> Modal.footer []
            [ Button.submitButton
                [ Button.outlineInfo
                , Button.disabled (model.inFlight || model.saving)
                , Button.attrs [ Attr.form "set-time" ]
                ]
                [ text
                    (if model.saving then
                        "Отправка…"

                     else
                        "Установить"
                    )
                ]
            , Button.button [ Button.outlineSecondary, Button.onClick <| AnimateModal Modal.hiddenAnimated ] [ text "Закрыть" ]
            ]
        |> Modal.view model.modalVisibility


weekdayOption : String -> Int -> Time.Weekday -> Select.Item Msg
weekdayOption selected index day =
    let
        value =
            String.fromInt (index + 1)
    in
    Select.item [ Attr.value value, Attr.selected (selected == value) ] [ text (weekdayToString day) ]


displayDate : String -> String
displayDate value =
    case String.split "-" value of
        [ year, month, day ] ->
            String.join "/" [ day, month, String.right 2 year ]

        _ ->
            value


clockState : String -> String
clockState state =
    case state of
        "RUNNING" ->
            "Часы идут"

        "STOPPED" ->
            "Часы остановлены"

        _ ->
            "Ошибка часов"


subscriptions : Model -> Sub Msg
subscriptions model =
    Sub.batch
        [ Time.every 1000 (always Poll)
        , Modal.subscriptions model.modalVisibility AnimateModal
        ]



-- HTTP


getTime : Cmd Msg
getTime =
    Http.request
        { method = "GET"
        , headers = []
        , url = baseUrl ++ "/time"
        , body = Http.emptyBody
        , expect = Http.expectJson TimeReceived timeDecoder
        , timeout = Just 5000
        , tracker = Nothing
        }


setTime : Encode.Value -> Cmd Msg
setTime payload =
    Http.request
        { method = "POST"
        , headers = []
        , url = baseUrl ++ "/time"
        , body = Http.jsonBody payload
        , expect = Http.expectJson TimeSet Decode.string
        , timeout = Just 5000
        , tracker = Nothing
        }
