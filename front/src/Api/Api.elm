module Api.Api exposing (RtcReading(..), RtcTime, baseUrl, setTimePayload, timeDecoder)

import Json.Decode as Decode exposing (Decoder)
import Json.Encode as Encode
import Time exposing (Weekday(..))


type RtcReading
    = ClockTime RtcTime
    | ClockError String


type alias RtcTime =
    { date : String
    , time : String
    , weekday : Weekday
    , state : String
    , powerFail : Bool
    }


baseUrl : String
baseUrl =
    "http://localhost:8080"


setTimePayload : String -> String -> Maybe Encode.Value
setTimePayload dateTime weekday =
    case ( String.split "T" dateTime, decodeWeekday weekday ) of
        ( [ date, time ], Just _ ) ->
            let
                timeWithSeconds =
                    if hasNumericParts ":" [ 2, 2 ] time then
                        time ++ ":00"

                    else
                        time
            in
            if hasNumericParts "-" [ 4, 2, 2 ] date && hasNumericParts ":" [ 2, 2, 2 ] timeWithSeconds then
                Just
                    (Encode.object
                        [ ( "date", Encode.string date )
                        , ( "time", Encode.string timeWithSeconds )
                        , ( "weekday", Encode.string weekday )
                        ]
                    )

            else
                Nothing

        _ ->
            Nothing


timeDecoder : Decoder RtcReading
timeDecoder =
    Decode.string |> Decode.andThen decodeTimeLine


decodeTimeLine : String -> Decoder RtcReading
decodeTimeLine line =
    case String.split "," line of
        [ "TIME", date, time, weekday, state, powerFail ] ->
            case decodeWeekday weekday of
                Just day ->
                    if
                        hasNumericParts "-" [ 4, 2, 2 ] date
                            && hasNumericParts ":" [ 2, 2, 2 ] time
                            && List.member state [ "RUNNING", "STOPPED", "ERROR" ]
                            && List.member powerFail [ "0", "1" ]
                    then
                        Decode.succeed (ClockTime (RtcTime date time day state (powerFail == "1")))

                    else
                        Decode.fail "Invalid TIME fields"

                Nothing ->
                    Decode.fail "Invalid TIME weekday"

        [ "ERR", code ] ->
            Decode.succeed (ClockError code)

        _ ->
            Decode.fail ("Expected a TIME reply, got: " ++ line)


decodeWeekday : String -> Maybe Weekday
decodeWeekday value =
    case value of
        "1" -> Just Mon
        "2" -> Just Tue
        "3" -> Just Wed
        "4" -> Just Thu
        "5" -> Just Fri
        "6" -> Just Sat
        "7" -> Just Sun
        _ -> Nothing


hasNumericParts : String -> List Int -> String -> Bool
hasNumericParts separator widths value =
    let
        parts =
            String.split separator value
    in
    List.map String.length parts == widths && List.all (String.all Char.isDigit) parts
