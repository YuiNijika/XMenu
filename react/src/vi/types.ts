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
  dispatched: boolean
  infiniteAmmo: boolean
  updatedAtMs: number
  handlers: {
    giveItem: boolean
    setCount: boolean
    infiniteAmmo: boolean
    clearInfiniteAmmo: boolean
  }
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
