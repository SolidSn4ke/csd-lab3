{-# LANGUAGE LambdaCase #-}
{-# LANGUAGE OverloadedStrings #-}

module Main (main) where

import Control.Monad (unless)
import qualified Data.ByteString.Char8 as B
import Data.IORef (atomicModifyIORef', modifyIORef', newIORef, readIORef)
import Data.Maybe
import Lib (receiveLine, sendAll)
import System.Timeout (timeout)

main :: IO ()
main = do
    chunks <- newIORef ["", "P", "", "ON", "G", "\r", "\n"]
    let readChunk = atomicModifyIORef' chunks $ \case
            [] -> ([], B.empty)
            y : ys -> (ys, y)
    response <- timeout 1000000 (receiveLine readChunk)
    unless (response == Just "PONG") (fail "Fragmented PONG was not assembled")

    incomplete <- timeout 50000 (receiveLine (pure B.empty))
    unless (isNothing incomplete) (fail "Empty reads completed a response")

    bytes <- newIORef B.empty
    let writeChunk chunk = do
            modifyIORef' bytes (<> B.take 2 chunk)
            pure (min 2 (B.length chunk))
    sendAll writeChunk "PING\n"
    sent <- readIORef bytes
    unless (sent == "PING\n") (fail "Partial writes lost bytes")
    putStrLn "Serial framing tests passed"
