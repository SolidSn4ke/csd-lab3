{-# LANGUAGE CPP #-}
{-# LANGUAGE ForeignFunctionInterface #-}

module Serial (withSerial115200) where

import System.Hardware.Serialport
import System.IO (Handle, hSetBinaryMode)

#ifndef mingw32_HOST_OS
import Control.Exception (bracket)
import Foreign.C.Error (throwErrnoIfMinus1_)
import Foreign.C.Types (CInt (..))
import GHC.IO.Handle (hDuplicate)
import System.Posix.IO (closeFd, handleToFd)

foreign import ccall unsafe "backend_serial_set_baud_115200"
    setNativeBaud :: CInt -> IO CInt
#endif

withSerial115200 :: FilePath -> (Handle -> IO a) -> IO a
withSerial115200 port action = hWithSerial port settings $ \handle -> do
    hSetBinaryMode handle True
#ifndef mingw32_HOST_OS
    -- On this Linux toolchain the unix/serialport combination programs
    -- CS115200 as 4098 baud. Configure the existing descriptor through
    -- native termios so B115200 is interpreted by the system C library.
    -- A duplicate shares the terminal settings while preserving the Handle.
    bracket (hDuplicate handle >>= handleToFd) closeFd $ \descriptor ->
        throwErrnoIfMinus1_ "configure UART at 115200 baud"
            (setNativeBaud (fromIntegral descriptor))
#endif
    action handle
  where
    settings = defaultSerialSettings
        { commSpeed = CS115200
        , bitsPerWord = 8
        , stopb = One
        , parity = NoParity
        , flowControl = NoFlowControl
        , timeout = 1
        }
