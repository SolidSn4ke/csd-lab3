{-# LANGUAGE OverloadedStrings #-}

module Main (main) where

import qualified Data.ByteString.Char8 as B
import GHC.IO.Handle (Handle)
import Lib (receiveLine)
import Network.Wai.Middleware.Cors (simpleCors)
import Serial (withSerial115200)
import System.Environment (getArgs)
import System.Exit (die)
import qualified System.Timeout as Timeout
import TimeRequest (TimeRequest (date, time, weekday))
import Web.Scotty (ActionM, get, json, jsonData, liftIO, middleware, post, scotty)

main :: IO ()
main = do
    args <- getArgs
    port <- case args of
        [path] -> pure path
        _ -> die "Использование: backend-exe <COM-порт>, например /dev/ttyUSB1"
    withSerial115200 port $ \serial -> do
        scotty 8080 $ do
            middleware simpleCors
            get "/ping" $ do
                uartRoute serial "PING\n"

            get "/time" $ do
                uartRoute serial "GET\n"

            post "/time" $ do
                body <- jsonData :: ActionM TimeRequest
                uartRoute serial $ B.pack $ flip (++) "\n" $ foldl1 (\s e -> s ++ "," ++ e) ["SET", date body, time body, weekday body]

uartRoute :: Handle -> B.ByteString -> ActionM ()
uartRoute serial msg = do
    response <- liftIO $ Timeout.timeout 3000000 $ do
        B.hPutStr serial msg
        receiveLine (B.hGetSome serial 1)

    case response of
        Nothing -> json ("Failed to get a response from stm32" :: String)
        Just s -> json $ B.unpack s
