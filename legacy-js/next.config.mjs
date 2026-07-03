// next.config.mjs

import withPWA from 'next-pwa'

const isDev = process.env.NODE_ENV === 'development'

const pwaOptions = {
  dest: 'public',
  disable: isDev,
  runtimeCaching: [
    {
      // Always go to network for API calls
      urlPattern: /^\/api\//,
      handler: 'NetworkOnly',
      options: { cacheName: 'api-calls' },
    },
  ],
  // exclude dynamic-css-manifest.json (and your other build-time manifests) from precache
  buildExcludes: [
    /middleware-manifest\.json$/,
    /webpack-runtime\.js$/,
    /_next\/dynamic-css-manifest\.json$/,
  ],
  // optional fallback if someone tries to fetch it
  fallbacks: {
    '/_next/dynamic-css-manifest.json': '/404.html',
  },
}

const nextConfig = {
  reactStrictMode: true,

  async headers() {
    const connectSrc = [
      "'self'",
      'https://api.sokomoja360.co.ke',
      'https://*.digitaloceanspaces.com',
      ...(isDev ? ['ws://localhost:3000'] : []),
    ].join(' ')

    return [
      {
        source: '/(.*)',
        headers: [
          {
            key: 'Content-Security-Policy',
            value: [
              "default-src 'self'",
              "script-src 'self' blob: 'unsafe-eval' 'unsafe-inline'",
              "style-src 'self' 'unsafe-inline'",
              "img-src 'self' data: blob: https://*.digitaloceanspaces.com",
              "media-src https://*.digitaloceanspaces.com",
              `connect-src ${connectSrc}`,
              "font-src 'self' https://fonts.gstatic.com",
              "object-src 'none'",
              "frame-ancestors 'none'",
              "base-uri 'self'",
              "form-action 'self'",
              "block-all-mixed-content",
              "upgrade-insecure-requests",
            ].join('; ')
          }
        ]
      }
    ]
  },

  webpack(config, { isServer, webpack }) {
    config.resolve.fallback = {
      ...(config.resolve.fallback || {}),
      fs: false, net: false, dns: false,
      tls: false, child_process: false,
      crypto: false, stream: false,
      events: false,
    }

    config.plugins.push(
      new webpack.IgnorePlugin({ resourceRegExp: /^node:/ }),
      new webpack.IgnorePlugin({ resourceRegExp: /^formidable$/ })
    )

    if (isServer) {
      config.externals = Array.isArray(config.externals)
        ? [...config.externals, /^formidable$/]
        : [config.externals, /^formidable$/]
    }

    return config
  },
}

export default withPWA(pwaOptions)(nextConfig)
