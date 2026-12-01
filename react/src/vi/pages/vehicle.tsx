import { useEffect, useMemo, useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { runAction, runActionQuiet } from '@/lib/actions'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import { Field, NumberField, ValueRow, formatVector } from '@/vi/components'
import type {
  ViSnapshot,
  ViVehicleCatalog,
  ViVehicleCatalogItem,
  ViVehiclePreset,
  ViVehicleSpawnStatus,
} from '@/vi/types'

type Props = {
  snapshot: ViSnapshot | null
  refresh: () => void
}

export function ViVehiclePage({ snapshot, refresh }: Props) {
  const { t, lang } = useI18n()
  const vehicle = snapshot?.vehicle
  const [presets, setPresets] = useState<ViVehiclePreset[]>([])
  const [presetIndex, setPresetIndex] = useState(0)
  const [recipe, setRecipe] = useState('0')
  const [extra, setExtra] = useState('0')
  const [extraEnabled, setExtraEnabled] = useState(true)
  const [dirt, setDirt] = useState([0])
  const [catalog, setCatalog] = useState<ViVehicleCatalogItem[]>([])
  const [catalogAvailable, setCatalogAvailable] = useState(false)
  const [search, setSearch] = useState('')
  const [model, setModel] = useState('0')
  const [distance, setDistance] = useState('12')
  const [spawn, setSpawn] = useState<ViVehicleSpawnStatus | null>(null)
  const [nitro, setNitro] = useState(false)

  useEffect(() => {
    let alive = true
    call<ViVehiclePreset[]>('vi.vehicle.presets')
      .then((items) => {
        if (alive) setPresets(Array.isArray(items) ? items : [])
      })
      .catch(() => {})
    call<boolean>('vi.vehicle.nitro')
      .then((enabled) => {
        if (alive) setNitro(Boolean(enabled))
      })
      .catch(() => {})
    return () => {
      alive = false
    }
  }, [])

  useEffect(() => {
    let alive = true
    call<ViVehicleCatalog>('vi.vehicle.catalog')
      .then((result) => {
        if (!alive) return
        setCatalog(Array.isArray(result?.items) ? result.items : [])
        setCatalogAvailable(Boolean(result?.spawnAvailable))
      })
      .catch(() => {})
    const timer = window.setInterval(() => {
      call<ViVehicleSpawnStatus>('vi.vehicle.spawnStatus')
        .then((status) => {
          if (!alive) return
          setSpawn(status)
          if (status.detected) refresh()
        })
        .catch(() => {})
    }, 700)
    return () => {
      alive = false
      window.clearInterval(timer)
    }
  }, [refresh])

  const filtered = useMemo(() => {
    const keyword = search.trim().toLowerCase()
    const items = keyword
      ? catalog.filter(
          (item) =>
            item.name.toLowerCase().includes(keyword) ||
            item.internalName.toLowerCase().includes(keyword) ||
            item.categoryName.includes(keyword),
        )
      : catalog
    return items
  }, [catalog, search])

  const selectedPreset = presets[presetIndex]
  const presetLabel = (preset: ViVehiclePreset) => (lang === 'en' ? preset.nameEn : preset.name)

  const toggleGod = async (enabled: boolean) => {
    await runActionQuiet('vi.vehicle.godMode', { enabled })
    refresh()
  }

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.vehicle.current')}</CardTitle>
          <CardDescription>{t('vi.vehicle.scopeHint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid gap-5 md:grid-cols-2">
          <div>
            <ValueRow
              label={t('vi.vehicle.entity')}
              value={vehicle?.valid ? vehicle.vehicle : t('vi.common.unavailable')}
            />
            <ValueRow label={t('vi.session.position')} value={formatVector(vehicle?.position, 2)} />
            <ValueRow label={t('vi.session.rotation')} value={formatVector(vehicle?.rotation, 2)} />
            <ValueRow
              label={t('vi.session.upsideDown')}
              value={t(vehicle?.upsideDown ? 'vi.common.yes' : 'vi.common.no')}
            />
          </div>
          <div className="flex flex-col gap-3">
            <label className="flex items-center justify-between rounded-xl border border-border/60 px-4 py-3 text-sm">
              <span>{t('vi.vehicle.godMode')}</span>
              <Switch checked={vehicle?.god ?? false} onCheckedChange={toggleGod} />
            </label>
            <div className="grid grid-cols-2 gap-2">
              <Button
                disabled={!vehicle?.valid}
                onClick={() => void runAction('vi.vehicle.repair', undefined, 'vi.vehicle.repair')}
              >
                {t('vi.vehicle.repair')}
              </Button>
              <Button
                variant="outline"
                disabled={!vehicle?.valid}
                onClick={() => void runAction('vi.vehicle.flip', undefined, 'vi.vehicle.flip')}
              >
                {t('vi.vehicle.flip')}
              </Button>
              <Button
                variant="outline"
                disabled={!vehicle?.valid}
                onClick={() => void runAction('vi.vehicle.engine', { on: true }, 'vi.vehicle.engineOn')}
              >
                {t('vi.vehicle.engineOn')}
              </Button>
              <Button
                variant="outline"
                disabled={!vehicle?.valid}
                onClick={() => void runAction('vi.vehicle.engine', { on: false }, 'vi.vehicle.engineOff')}
              >
                {t('vi.vehicle.engineOff')}
              </Button>
              <Button
                variant="outline"
                disabled={!vehicle?.valid}
                onClick={() => void runAction('vi.vehicle.refillFuel', undefined, 'vi.vehicle.refillFuel')}
              >
                {t('vi.vehicle.refillFuel')}
              </Button>
            </div>
            <label className="flex items-center justify-between rounded-xl border border-border/60 px-4 py-3 text-sm">
              <span>{t('vi.vehicle.nitro')}</span>
              <Switch
                checked={nitro}
                onCheckedChange={(enabled) => {
                  void runActionQuiet('vi.vehicle.nitro', { enabled }).then((ok) => {
                    setNitro(ok ? enabled : !enabled)
                  })
                }}
              />
            </label>
            <p className="text-xs leading-relaxed text-muted-foreground">
              {t('vi.vehicle.nitroHint')}
            </p>
            <Button
              disabled={!vehicle?.valid}
              onClick={() =>
                void runAction('vi.vehicle.teleportWaypoint', undefined, 'vi.vehicle.teleportWaypoint')
              }
            >
              {t('vi.vehicle.teleportWaypoint')}
            </Button>
          </div>
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.vehicle.spawn')}</CardTitle>
          <CardDescription>{t('vi.vehicle.spawnHint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid gap-4 md:grid-cols-2">
          <div className="flex flex-col gap-3">
            <Field label={t('vi.vehicle.search')}>
              <input
                value={search}
                onChange={(event) => setSearch(event.currentTarget.value)}
                placeholder={t('vi.vehicle.searchHint')}
                className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
              />
            </Field>
            <Field
              label={t('vi.vehicle.model')}
              hint={`${filtered.length} / ${catalog.length}`}
            >
              <select
                value={model}
                onChange={(event) => setModel(event.currentTarget.value)}
                className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
              >
                <option value="0">{t('vi.vehicle.currentModel')}</option>
                {filtered.map((item) => (
                  <option key={item.model} value={item.model}>
                    {lang === 'en' ? item.nameEn : item.name} ·{' '}
                    {lang === 'en' ? item.categoryNameEn : item.categoryName}
                  </option>
                ))}
              </select>
            </Field>
          </div>
          <div className="flex flex-col gap-3">
            <NumberField
              label={t('vi.vehicle.distance')}
              value={distance}
              onChange={setDistance}
              hint={t('vi.vehicle.distanceHint')}
            />
            <div className="flex flex-wrap gap-2">
              <Button
                disabled={!catalogAvailable}
                onClick={() =>
                  void runAction('vi.vehicle.spawn', {
                    model,
                    distance: Number(distance),
                  })
                }
              >
                {t('vi.vehicle.spawnNow')}
              </Button>
              <Button
                variant="outline"
                onClick={() => void runAction('vi.vehicle.cancelSpawn', undefined, 'vi.vehicle.cancelSpawn')}
              >
                {t('vi.vehicle.cancelSpawn')}
              </Button>
            </div>
            <ValueRow
              label={t('vi.vehicle.spawnState')}
              value={
                spawn?.busy || spawn?.state !== 'idle'
                  ? t(`vi.vehicle.spawnState.${spawn?.state ?? 'idle'}`)
                  : t('vi.common.no')
              }
            />
            {spawn?.detected ? (
              <ValueRow label={t('vi.vehicle.spawnedEntity')} value={spawn.vehicle} />
            ) : null}
          </div>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.vehicle.appearance')}</CardTitle>
          <CardDescription>{t('vi.vehicle.appearanceHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <Field label={t('vi.vehicle.preset')} hint={selectedPreset?.hashHex}>
            <select
              value={presetIndex}
              onChange={(event) => setPresetIndex(Number(event.currentTarget.value))}
              className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
            >
              {presets.map((preset, index) => (
                <option key={preset.hashHex} value={index}>
                  {presetLabel(preset)}
                </option>
              ))}
            </select>
          </Field>
          <Button
            disabled={!vehicle?.valid || !selectedPreset}
            onClick={() =>
              void runAction('vi.vehicle.preset', { hash: selectedPreset?.hash ?? 0 })
            }
          >
            {t('vi.vehicle.applyPreset')}
          </Button>
          <div className="flex flex-col gap-2">
            <NumberField label={t('vi.vehicle.recipe')} value={recipe} onChange={setRecipe} />
            <div className="flex flex-wrap gap-2">
              <Button
                disabled={!vehicle?.valid}
                onClick={() =>
                  void runAction('vi.vehicle.recipe', {
                    hash: Number(recipe),
                    remove: false,
                  })
                }
              >
                {t('vi.common.add')}
              </Button>
              <Button
                variant="outline"
                disabled={!vehicle?.valid}
                onClick={() =>
                  void runAction('vi.vehicle.recipe', {
                    hash: Number(recipe),
                    remove: true,
                  })
                }
              >
                {t('vi.common.remove')}
              </Button>
            </div>
          </div>
          <div className="grid items-start gap-3 sm:grid-cols-2">
            <NumberField label={t('vi.vehicle.extra')} value={extra} onChange={setExtra} />
            <label className="flex h-8 items-center justify-between gap-4 rounded-lg border border-border/60 px-3 text-sm">
              <span>{t('vi.common.enabled')}</span>
              <Switch checked={extraEnabled} onCheckedChange={setExtraEnabled} />
            </label>
          </div>
          <Button
            variant="outline"
            disabled={!vehicle?.valid}
            onClick={() =>
              void runAction('vi.vehicle.extra', {
                id: Number(extra),
                enabled: extraEnabled,
              })
            }
          >
            {t('vi.vehicle.applyExtra')}
          </Button>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.vehicle.dirt')}</CardTitle>
          <CardDescription>{t('vi.vehicle.dirtHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <div className="flex items-center justify-between text-xs text-muted-foreground">
            <span>{t('vi.vehicle.dirtLevel')}</span>
            <span className="font-semibold text-foreground">{dirt[0].toFixed(2)}</span>
          </div>
          <Slider
            value={dirt}
            min={0}
            max={1}
            step={0.01}
            onValueChange={(next) => setDirt(Array.isArray(next) ? next : [next])}
          />
          <Button
            disabled={!vehicle?.valid}
            onClick={() => void runAction('vi.vehicle.dirt', { level: dirt[0] })}
          >
            {t('vi.vehicle.applyDirt')}
          </Button>
          <div className="rounded-xl border border-border/60 p-3 text-xs leading-relaxed text-muted-foreground">
            {t('vi.vehicle.note')}
          </div>
        </CardContent>
      </Card>
    </div>
  )
}
