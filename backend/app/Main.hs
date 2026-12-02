{-# LANGUAGE OverloadedStrings #-}

module Main (main) where

import Control.Exception (IOException, catch, displayException)
import qualified Data.ByteString.Char8 as B
import Lib (receiveLine)
import Serial (withSerial115200)
import System.Environment (getArgs)
import System.Exit (die)
import qualified System.Timeout as Timeout

main :: IO ()
main = run `catch` reportError
  where
    reportError :: IOException -> IO ()
    reportError err = die ("Ошибка UART: " ++ displayException err)

run :: IO ()
run = do
    args <- getArgs
    port <- case args of
        [path] -> pure path
        _ -> die "Использование: backend-exe <COM-порт>, например /dev/ttyUSB1"
    withSerial115200 port $ \serial -> do
        response <- Timeout.timeout 3000000 $ do
            B.hPutStr serial "GET\n"
            putStrLn "Отправлено: PING"
            receiveLine (B.hGetSome serial 1)
        case response of
            Nothing -> die "Нет полного ответа на PING за 3 секунды. Проверьте порт и прошивку стенда."
            Just "PONG" -> putStrLn "Получено: PONG — соединение установлено"
            Just other -> die ("Ожидался PONG, получено: " ++ show (B.unpack other))
            
