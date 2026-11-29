import { Badge } from '@/components/ui/badge'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import type { MenuInfo } from '@/pages/settings'
import { ValueRow } from '@/vi/components'

type Props = {
  info: MenuInfo | null
}

export function ViAboutPage({ info }: Props) {
  const { t } = useI18n()
  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.about.title')}</CardTitle>
          <CardDescription>{t('vi.about.description')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <div className="flex flex-wrap items-center gap-2">
            <Badge variant="secondary">XMenu {info?.version ?? '--'}</Badge>
            <Badge variant="secondary">XBase {info?.xbaseVersion ?? '--'}</Badge>
            <Badge variant="outline">GTA VI</Badge>
          </div>
          <div className="flex flex-wrap gap-2">
            <Button
              variant="outline"
              onClick={() => void call('update.open', { url: 'https://github.com/YuiNijika/XMenu' })}
            >
              {t('about.github')}
            </Button>
            <Button
              variant="outline"
              onClick={() => void call('update.open', { url: 'https://space.bilibili.com/435502585' })}
            >
              {t('about.bilibili')}
            </Button>
          </div>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.about.runtime')}</CardTitle>
        </CardHeader>
        <CardContent>
          <ValueRow label={t('vi.about.ui')} value="React + WebView2" />
          <ValueRow label={t('vi.about.renderer')} value="WebView2 Chromium" />
          <ValueRow label={t('vi.about.author')} value={info?.author ?? '鼠子(YuiNijika)'} />
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.about.notice')}</CardTitle>
          <CardDescription>{t('vi.about.noticeText')}</CardDescription>
        </CardHeader>
      </Card>
    </div>
  )
}
