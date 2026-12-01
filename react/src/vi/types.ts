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
  health: number
  maxHealth: number
  stamina: number
  maxStamina: number
  armourAvailable: boolean
  armourParts: number
  god: boolean
  maxWanted: number
  updatedAtMs: number
}

export type ViProtections = {
  noRagdollAvailable: boolean
  invisibleAvailable: boolean
  longBreathAvailable: boolean
  bulletproofTyresAvailable: boolean
  noclipAvailable: boolean
  noRagdoll: boolean
  invisible: boolean
  longBreath: boolean
  bulletproofTyres: boolean
  noclip: boolean
  noclipSpeed: number
}

export type ViTeleportStatus = {
  busy: boolean
  placed: boolean
  state: string
  target: ViVector
  startedAtMs: number
}

export type ViSavedLocation = {
  index: number
  name: string
  x: number
  y: number
  z: number
  heading: number
}

export type ViLocations = {
  items: ViSavedLocation[]
}

export type ViProgress = {
  attributesAvailable: boolean
  relationshipAvailable: boolean
  criminalAvailable: boolean
  cashTransactionAvailable: boolean
  cashTransactionActive: boolean
  relationshipPending: boolean
  criminalPending: boolean[]
  state: string
  maxWanted: number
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
    giveWeapon: boolean
    setCount: boolean
    inventory: boolean
    infiniteAmmo: boolean
    refillAmmo: boolean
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
  timeScale: number
  weather: number
  weatherNext: number
  weatherBlend: number
  weatherFrozen: boolean
  weatherValid: boolean
  updatedAtMs: number
}

export type ViSnapshot = {
  runtime: ViRuntime
  player: ViPlayer
  weapon: ViWeaponState
  vehicle: ViVehicle
  world: ViWorld
  cash: ViCash
  protections: ViProtections
  teleport: ViTeleportStatus
  progress: ViProgress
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

export type ViVehicleCatalogItem = {
  model: string
  name: string
  nameEn: string
  internalName: string
  category: number
  categoryName: string
  categoryNameEn: string
}

export type ViVehicleCatalog = {
  items: ViVehicleCatalogItem[]
  spawnAvailable: boolean
}

export type ViVehicleSpawnStatus = {
  busy: boolean
  submitted: boolean
  detected: boolean
  model: string
  vehicle: string
  state: string
  startedAtMs: number
}

export type ViStaminaModifiers = {
  available: boolean
  active: boolean
  depletion: number
  recharge: number
  originalDepletion: number
  originalRecharge: number
}

export type ViWeatherType = {
  hash: number
  name: string
  nameEn: string
}

export type ViWeather = {
  available: boolean
  current: number
  currentName: string
  currentNameEn: string
  frozen: boolean
  types: ViWeatherType[]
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
