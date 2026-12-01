{-# LANGUAGE OverloadedStrings #-}

module Main (main) where

import qualified Data.ByteString.Char8 as B
import System.Hardware.Serialport

main :: IO ()
main = do
    let port = "/dev/ttyUSB0"

    s <- openSerial port defaultSerialSettings{commSpeed = CS115200}

    _ <- send s "PING\n"
    putStrLn "Данные отправлены"

    response <- recv s 100
    putStrLn $ "Получено: " ++ B.unpack response

    closeSerial s