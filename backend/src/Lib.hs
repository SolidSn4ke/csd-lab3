module Lib (sendAll, receiveLine) where

import Control.Concurrent (threadDelay)
import Control.Monad
import qualified Data.ByteString.Char8 as B

-- Serial writes may send fewer bytes than requested.
sendAll :: (B.ByteString -> IO Int) -> B.ByteString -> IO ()
sendAll write bytes
    | B.null bytes = pure ()
    | otherwise = do
        count <- write bytes
        if count < 0 || count > B.length bytes
            then ioError (userError "Invalid serial write result")
            else do
                when (count == 0) $ threadDelay 10000
                sendAll write (B.drop count bytes)

-- Empty reads mean no data yet; only LF completes a protocol response.
-- The caller supplies an overall timeout, including periods with no data.
receiveLine :: IO B.ByteString -> IO B.ByteString
receiveLine readChunk = go B.empty
  where
    go buffered = do
        chunk <- readChunk
        if B.null chunk
            then threadDelay 10000 >> go buffered
            else do
                let (part, suffix) = B.break (== '\n') chunk
                    line = buffered <> part
                if B.length line > 127
                    then ioError (userError "Serial response exceeds 127 bytes")
                    else
                        if B.null suffix
                            then go line
                            else
                                pure
                                    ( if not (B.null line) && B.last line == '\r'
                                        then B.init line
                                        else line
                                    )
