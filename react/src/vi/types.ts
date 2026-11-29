export type ViVector = {
  x: number
  y: number
  z: number
}

export type ViRuntime = {
  state: string
  ready: boolean
  hookInstalled: boolean
  profileValidated: boolean
  profile: string
  status: string
  handlerCount: number
  imageTimestamp: number
  imageSize: number
  imageBase: string
}

export type ViPlayer = {
  valid: boolean
  ped: string
  position: ViVector
  maxHealth: number
  god: boolean
  updatedAtMs: number
}

export type ViWeaponState = {
  hash: number
  quantity: number
  actualQuantity: number
  dispatched: boolean
  verified: boolean
  infiniteAmmo: boolean
  updatedAtMs: number
  handlers: {
    giveItem: boolean
    setCount: boolean
    inventory: boolean
    infiniteAmmo: boolean
    clearInfiniteAmmo: boolean
  }
}

export type ViCash = {
  amount: number
  valid: boolean
  available: boolean
  updatedAtMs: number
}

export type ViVehicle = {
  valid: boolean
  vehicle: string
  position: ViVector
  rotation: ViVector
  upsideDown: boolean
  god: boolean
  updatedAtMs: number
}

export type ViWorld = {
  valid: boolean
  hour: number
  minute: number
  second: number
  clockPaused: boolean
  updatedAtMs: number
}

export type ViSnapshot = {
  runtime: ViRuntime
  player: ViPlayer
  weapon: ViWeaponState
  vehicle: ViVehicle
  world: ViWorld
  cash: ViCash
}

export type ViWeapon = {
  name: string
  nameEn: string
  hash: number
  hashHex: string
}

export type ViVehiclePreset = {
  name: string
  nameEn: string
  hash: number
  hashHex: string
}

export type ViSettings = {
  lang: string
  fallbackLanguage: string
  hotkey: string
  width: number
  height: number
  stackTrace: boolean
  allowUnknownProfile: boolean
  configPath: string
  logPath: string
}

export type ViUpdateState = {
  checking: boolean
  available: boolean
  prompt: boolean
  currentVersion: string
  latestVersion: string
  releaseUrl: string
  source: string
  status: string
}
