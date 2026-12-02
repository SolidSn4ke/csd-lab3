{-# LANGUAGE DeriveGeneric #-}

module TimeRequest (TimeRequest (date, time, weekday)) where

import Data.Aeson (FromJSON, ToJSON)
import GHC.Generics (Generic)

data TimeRequest = TimeRequest
    { date :: String
    , time :: String
    , weekday :: String
    }
    deriving (Show, Eq, Generic)

instance ToJSON TimeRequest
instance FromJSON TimeRequest