// models/User.js

import mongoose from 'mongoose'

// ─── Sub-schemas ────────────────────────────────────────────────

// Embedded “verification” doc (your existing VerificationSchema)
const VerificationSchema = new mongoose.Schema({
  docType:       { type: String },
  frontUrl:      { type: String },
  backUrl:       { type: String },
  submittedAt:   { type: Date },
  status: {
    type:     String,
    enum:     ['unsubmitted','pending','approved','rejected'],
    default:  'unsubmitted',
  },
  reviewerNotes: { type: String },
  reviewedAt:    { type: Date },
}, { _id: false })

// New sub-schema for all social URLs
const SocialMediaSchema = new mongoose.Schema({
  facebook:  { type: String, default: '' },
  instagram: { type: String, default: '' },
  twitter:   { type: String, default: '' },
  linkedin:  { type: String, default: '' },
  youtube:   { type: String, default: '' },
  tiktok:    { type: String, default: '' },
  website:   { type: String, default: '' },
}, { _id: false })

// ─── Main User schema ───────────────────────────────────────────

const UserSchema = new mongoose.Schema({
  // --- auth & roles ---
  email: {
    type:      String,
    required:  true,
    unique:    true,
    trim:      true,
    lowercase: true,
  },
  password:     { type: String, required: true },
  role: {
    type:    String,
    enum:    ['admin','seller','buyer'],
    default: 'buyer',
  },

  // --- personal info ---
  fullName:     { type: String, default: '' },
  phone: {
    type:      String,
    required:  true,
    unique:    true,
    trim:      true,
  },
  businessName:{ type: String, default: '' },

  // --- location (formerly “Seller” fields) ---
  county:       { type: String, default: '' },
  constituency: { type: String, default: '' },
  ward:         { type: String, default: '' },
  nearbyTown:   { type: String, default: '' },

  // --- social media links (formerly in Seller.socialMedia) ---
  socialMedia:  { type: SocialMediaSchema, default: () => ({}) },

  // --- email reset & verification flags ---
  emailVerified:  { type: Boolean, default: false },
  resetToken:     { type: String },
  resetTokenExpiry:{ type: Date },

  // ─ embedded verification doc ─
  verification:   { type: VerificationSchema, default: () => ({}) },

  createdAt:      { type: Date, default: Date.now },
})

// Only one model, shared for both buyers & sellers
const MODEL_NAME = 'User'
export default mongoose.models[MODEL_NAME] ||
       mongoose.model(MODEL_NAME, UserSchema)
