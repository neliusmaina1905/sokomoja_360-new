// models/Listing.js

import mongoose from 'mongoose'
const { Schema } = mongoose

// ── Review sub-schema ─────────────────────────────────────────────
const ReviewSchema = new Schema({
  user:      { type: Schema.Types.ObjectId, ref: 'User', required: true },
  rating:    { type: Number, min: 1, max: 5, required: true },
  comment:   { type: String, default: '' },
  createdAt: { type: Date, default: Date.now },
}, { _id: false })

// ── Report sub-schema ─────────────────────────────────────────────
const ReportSchema = new Schema({
  user:      { type: Schema.Types.ObjectId, ref: 'User', required: true },
  reason:    { type: String, required: true },
  createdAt: { type: Date, default: Date.now },
}, { _id: false })

// ── Main Listing schema ───────────────────────────────────────────
const ListingSchema = new Schema({
  title:          { type: String, required: true },
  description:    { type: String },

  // ← Video support
  videoLink:      { type: String },   // external video URL
  videos:         [String],           // uploaded video URLs

  // ← Images
  images:         [String],           // image URLs

  price:          { type: Number },

  // 4-level category hierarchy
  categoryGroup:  { type: String, required: true },
  category:       { type: String, required: true },
  subcategory:    { type: String, default: '' },
  subsubcategory: { type: String, default: '' },

  tags:           [String],

  location: {
    county:       String,
    constituency: String,
    ward:         String,
    town:         String,
  },

  seller:   { type: Schema.Types.ObjectId, ref: 'User', required: true },

  status:   {
    type:      String,
    enum:      ['pending', 'approved', 'rejected', 'suspended', 'archived'],
    default:   'pending',
    lowercase: true,
  },

  // remember previous status when archiving
  previousStatus: {
    type:      String,
    enum:      ['pending', 'approved', 'rejected', 'suspended'],
    default:   null,
    lowercase: true,
  },

  reports:  [ReportSchema],

  // ← View-count tracking
  views:    { type: Number, default: 0 },

  // ← Ratings & reviews
  reviews:       [ReviewSchema],
  averageRating: { type: Number, default: 0 },

}, {
  timestamps: true,  // ← Adds createdAt & updatedAt automatically
})

// ── Safe model registration ───────────────────────────────────────
const Listing = mongoose.models.Listing
  ? mongoose.models.Listing
  : mongoose.model('Listing', ListingSchema)

export default Listing
