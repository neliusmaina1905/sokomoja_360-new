// models/SiteConfig.js
import mongoose from 'mongoose'

const SiteConfigSchema = new mongoose.Schema({
  siteName: { type: String, default: 'SokoMoja' },
  logoUrl: { type: String, default: '' },
  themeColor: { type: String, default: '#001f3f' },
  footerText: { type: String, default: '© 2025 SokoMoja. All rights reserved.' },
  termsOfServiceUrl: { type: String, default: '/terms' },
  privacyPolicyUrl: { type: String, default: '/privacy' },
  maintenanceMode: { type: Boolean, default: false },
  // add any other site-wide settings here
}, { timestamps: true })

export default mongoose.models.SiteConfig ||
  mongoose.model('SiteConfig', SiteConfigSchema)
