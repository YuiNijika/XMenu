import { useCallback, useEffect, useState } from 'react'
import { TriangleAlert } from 'lucide-react'
import { Alert, AlertTitle } from '@/components/ui/alert'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Switch } from '@/components/ui/switch'
import { runAction, runActionQuiet } from '@/lib/actions'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import { Field, NumberField } from '@/vi/components'
import type { ViWeapon, ViWeaponState } from '@/vi/types'

type Props = {
  refresh: () => void
}

export function ViWeaponPage({ refresh }: Props) {
  const { t, lang } = useI18n()
  const [weapons, setWeapons] = useState<ViWeapon[]>([])
  const [index, setIndex] = useState(0)
  const [quantity, setQuantity] = useState('1')
  const [ammo, setAmmo] = useState('500')
  const [infinite, setInfinite] = useState(false)
  const [state, setState] = useState<ViWeaponState | null>(null)
  const [loading, setLoading] = useState(true)
  const [error, setError] = useState('')

  const loadState = useCallback(async () => {
    try {
      const snapshot = await call<ViWeaponState>('vi.weapon.snapshot')
      setState(snapshot)
      setInfinite(Boolean(snapshot?.infiniteAmmo))
    } catch {
      // 状态读取失败不影响武器目录与操作
    }
  }, [])

  const loadCatalog = useCallback(async () => {
    try {
      const items = await call<ViWeapon[]>('vi.weapon.catalog')
      if (!Array.isArray(items) || items.length === 0) {
        throw new Error('empty weapon catalog')
      }
      setWeapons(items)
      setIndex((current) => (current >= items.length ? 0 : current))
    } catch (cause) {
      setWeapons([])
      setError(cause instanceof Error ? cause.message : String(cause))
    } finally {
      setLoading(false)
    }
  }, [])

  useEffect(() => {
    void loadCatalog()
    void loadState()
  }, [loadCatalog, loadState])

  useEffect(() => {
    if (!state?.hash || weapons.length === 0) return
    const matched = weapons.findIndex((weapon) => weapon.hash === state.hash)
    if (matched >= 0) setIndex(matched)
  }, [state?.hash, weapons])

  const selected = weapons[index]
  const label = (weapon: ViWeapon) => (lang === 'en' ? weapon.nameEn : weapon.name)
  const handlers = state?.handlers
  const handlerLabel = (name: string, available?: boolean) =>
    `${name}: ${available ? t('vi.common.yes') : t('vi.common.no')}`

  const afterMutation = () => {
    window.setTimeout(() => {
      void loadState()
      refresh()
    }, 350)
  }

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Alert className="border-amber-500/40 bg-amber-500/10 text-amber-200 lg:col-span-2">
        <TriangleAlert />
        <AlertTitle>{t('vi.weapon.warning')}</AlertTitle>
      </Alert>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.weapon.title')}</CardTitle>
          <CardDescription>{t('vi.weapon.hint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid gap-4 md:grid-cols-2">
          <Field label={t('vi.weapon.select')} hint={selected?.hashHex}>
            <select
              value={index}
              onChange={(event) => setIndex(Number(event.currentTarget.value))}
              className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
            >
              {weapons.map((weapon, weaponIndex) => (
                <option key={weapon.hashHex} value={weaponIndex}>
                  {label(weapon)}
                </option>
              ))}
            </select>
          </Field>
          <NumberField
            label={t('vi.weapon.quantity')}
            value={quantity}
            onChange={setQuantity}
            hint={t('vi.weapon.quantityHint')}
          />
        </CardContent>
        {loading ? (
          <p className="px-4 text-xs text-muted-foreground">{t('vi.weapon.loading')}</p>
        ) : null}
        {error ? (
          <div className="mx-4 rounded-xl border border-destructive/40 bg-destructive/10 px-4 py-3 text-sm">
            <p className="text-destructive">{t('vi.weapon.catalogError')}</p>
            <p className="mt-1 break-all text-xs text-muted-foreground">{error}</p>
            <Button
              className="mt-3"
              size="sm"
              variant="outline"
              onClick={() => {
                setLoading(true)
                setError('')
                void loadCatalog()
              }}
            >
              {t('vi.weapon.retry')}
            </Button>
          </div>
        ) : null}
        {handlers ? (
          <div className="mx-4 mt-2 flex flex-wrap gap-x-4 gap-y-1 text-xs text-muted-foreground">
            <span>{handlerLabel('GIVE_ITEM', handlers.giveItem)}</span>
            <span>{handlerLabel('SET_INVENTORY_ITEM_COUNT', handlers.setCount)}</span>
            <span>{handlerLabel(t('vi.weapon.inventoryHandler'), handlers.inventory)}</span>
            <span>{handlerLabel('INFINITE_AMMO', handlers.infiniteAmmo)}</span>
            <span>{handlerLabel('REFILL_AMMO', handlers.refillAmmo)}</span>
          </div>
        ) : null}
        {handlers && !handlers.giveItem ? (
          <p className="mx-4 mt-2 rounded-xl border border-amber-500/40 bg-amber-500/10 px-4 py-2 text-xs text-amber-200">
            {t('vi.weapon.giveItemMissing')}
          </p>
        ) : null}
        <div className="flex flex-wrap gap-2 px-4">
          <Button
            disabled={!selected}
            onClick={() => {
              void runAction('vi.weapon.give', {
                hash: selected?.hash ?? 0,
                quantity: Number(quantity),
              }).then(afterMutation)
            }}
          >
            {t('vi.weapon.give')}
          </Button>
          <Button
            variant="outline"
            disabled={!selected}
            onClick={() => {
              void runAction('vi.weapon.ammo', {
                hash: selected?.hash ?? 0,
                count: Number(ammo),
              }).then(afterMutation)
            }}
          >
            {t('vi.weapon.setAmmo')}
          </Button>
          <Button
            variant="outline"
            onClick={() => {
              void runAction('vi.weapon.refillAmmo', undefined, 'vi.weapon.refillAmmo')
                .then(afterMutation)
            }}
          >
            {t('vi.weapon.refillAmmo')}
          </Button>
        </div>
        {state?.verified ? (
          <p className="px-4 pt-2 text-xs text-muted-foreground">
            {t('vi.weapon.actualQuantity').replace(
              '{count}',
              String(state.actualQuantity),
            )}
          </p>
        ) : null}
        <p className="px-4 pb-4 text-xs text-muted-foreground">
          {state?.dispatched
            ? t('vi.weapon.lastAction')
                .replace('{hash}', state.hash.toString(16).toUpperCase().padStart(8, '0'))
                .replace('{count}', String(state.quantity))
            : t('vi.weapon.notDispatched')}
        </p>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.weapon.infiniteAmmo')}</CardTitle>
          <CardDescription>{t('vi.weapon.infiniteHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-wrap items-end gap-4">
          <label className="flex min-w-52 items-center justify-between gap-4 rounded-xl border border-border/60 px-4 py-3 text-sm">
            <span>{t('vi.weapon.infiniteAmmo')}</span>
            <Switch
              checked={infinite}
              disabled={!selected}
              onCheckedChange={(enabled) => {
                setInfinite(enabled)
                void runActionQuiet('vi.weapon.infiniteAmmo', {
                  enabled,
                  hash: selected?.hash ?? 0,
                }).then((ok) => {
                  if (ok) afterMutation()
                })
              }}
            />
          </label>
          <NumberField
            label={t('vi.weapon.ammo')}
            value={ammo}
            onChange={setAmmo}
            className="w-40"
          />
        </CardContent>
      </Card>
    </div>
  )
}
